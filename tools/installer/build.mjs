// Usage: node build.mjs <merged.bin> <name> <version> <out.html>
// Packs the merged firmware image and the flasher into one HTML file.
import { createHash } from "node:crypto";
import { readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { build } from "esbuild";

const [binPath, name, version, outPath] = process.argv.slice(2);
if (!outPath) {
  console.error("usage: node build.mjs <merged.bin> <name> <version> <out.html>");
  process.exit(1);
}
const here = dirname(fileURLToPath(import.meta.url));
const bin = readFileSync(binPath);

const bundle = await build({
  entryPoints: [join(here, "installer.js")],
  bundle: true,
  minify: true,
  format: "iife",
  target: "chrome100",
  write: false,
});
// "</script" inside the bundle would end the inline script element early.
const js = bundle.outputFiles[0].text.replaceAll("</script", "<\\/script");

const info = {
  name,
  version,
  chip: "ESP32-S3",
  size: bin.length,
  sha256: createHash("sha256").update(bin).digest("hex"),
};

// Function replacements: "$" in the inserted text must stay literal.
const html = readFileSync(join(here, "template.html"), "utf8")
  .replace("/*FIRMWARE_INFO*/", () => JSON.stringify(info))
  .replace("/*FIRMWARE_DATA*/", () => bin.toString("base64"))
  .replace("/*INSTALLER_JS*/", () => js);
writeFileSync(outPath, html);
console.log(`${outPath}: ${html.length} bytes, firmware ${info.size} bytes, sha256 ${info.sha256}`);
