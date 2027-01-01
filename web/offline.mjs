// Build an offline edition from the installed site. No HTTP server is needed.
import { readFileSync, readdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";

const [, , root, output] = process.argv;
if (!root || !output) throw new Error("Usage: node web/offline.mjs <web folder> <output.html>");
const read = (file, encoding = "utf8") => readFileSync(join(root, file), encoding);
const assets = { wasm: read("game.wasm", "base64") };
for (const name of readdirSync(join(root, "graphics"), { recursive: true })) {
  if (!name.endsWith(".png")) continue;
  const file = "graphics/" + name.replaceAll("\\", "/");
  assets[file] = "data:image/png;base64," + read(file, "base64");
}
const font = "fonts/KOMIKAP_.ttf";
assets[font] = "data:font/ttf;base64," + read(font, "base64");

const notices = ["CREDITS.md", "LICENSE", "SFML-license.md", "fonts/Komika-terms.txt"]
  .map(name => read(name)).join("\n\n").replaceAll("&", "&amp;").replaceAll("<", "&lt;");
const html = read("index.html")
  .replace('<link rel="stylesheet" href="style.css">', () => "<style>" + read("style.css") + "</style>")
  .replace(/<script defer src="([^"]+)"><\/script>/g, "")
  .replace("</body>", () => [
    '<div hidden id="licences"><pre>' + notices + "</pre></div>",
    "<script>window.embeddedGame=" + JSON.stringify(assets) + ";</script>",
    ...["game.js", "controls.js", "loader.js"].map(file =>
      "<script>" + read(file).replace(/<\/script/gi, "<\\/script") + "</script>"),
    "</body>"
  ].join("\n"));
writeFileSync(output, html);
