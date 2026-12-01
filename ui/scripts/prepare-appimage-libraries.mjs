import { execFileSync } from "node:child_process";
import { copyFileSync, existsSync, mkdirSync } from "node:fs";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

const soname = "libSDL2_image-2.0.so.0";
const outputDir = fileURLToPath(new URL("../src-tauri/target/appimage-libraries/", import.meta.url));

try {
  const libraries = execFileSync("/sbin/ldconfig", ["-p"], { encoding: "utf8" });
  const library = libraries.split("\n")
    .map(line => line.trim().split(" => "))
    .find(([entry]) => entry === `${soname} (libc6,x86-64)`)?.[1];
  if (!library || !existsSync(library)) {
    throw new Error(`Install the x86-64 SDL2_image runtime (${soname}) in the Linux build environment. On Ubuntu or Debian, install libsdl2-image-2.0-0.`);
  }

  const license = [
    "/usr/share/doc/libsdl2-image-2.0-0/copyright",
    "/usr/share/licenses/SDL2_image/LICENSE.txt",
    "/usr/share/licenses/sdl2_image/LICENSE",
  ].find(existsSync);
  if (!license) {
    throw new Error("Could not find the SDL2_image license from the installed package.");
  }

  mkdirSync(outputDir, { recursive: true });
  copyFileSync(library, join(outputDir, soname));
  copyFileSync(license, join(outputDir, "SDL2_image.LICENSE"));
} catch (error) {
  console.error(`Could not prepare AppImage libraries: ${error.message}`);
  process.exitCode = 1;
}
