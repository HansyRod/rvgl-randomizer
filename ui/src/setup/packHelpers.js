import { invoke } from "@tauri-apps/api/core";
import { join } from "@tauri-apps/api/path";

export const handleTogglePack = async (packIndex, type, scanResult, updateCategoryCtx) => {
  if (!scanResult) return;
  const newResult = structuredClone(scanResult);
  const pack = newResult.contentPacks[packIndex];

  if (type === "cars") {
    pack.useCars = !pack.useCars;
    if (pack.useCars && pack.cars.length === 0 && pack.hasCars) {
      updateCategoryCtx("app", { isFetchingPack: true });
      try {
        pack.cars = await invoke("scan_cars_folder", { folderPath: await join(pack.absolutePath, "cars") });
      } catch (e) {
        console.error(e);
      } finally {
        updateCategoryCtx("app", { isFetchingPack: false });
      }
    }
  } else if (type === "tracks") {
    pack.useTracks = !pack.useTracks;
    if (pack.useTracks && pack.tracks.length === 0 && pack.hasTracks) {
      updateCategoryCtx("app", { isFetchingPack: true });
      try {
        pack.tracks = await invoke("scan_levels_folder", { folderPath: await join(pack.absolutePath, "levels") });
      } catch (e) {
        console.error(e);
      } finally {
        updateCategoryCtx("app", { isFetchingPack: false });
      }
    }
  }
  updateCategoryCtx("setup", { scanResult: newResult });
};

export function getLauncherSupportPacks(installPath = "") {
  const parts = installPath.toLowerCase().split(/[\\/]/);
  const executable = parts.at(-1);
  const isLinux = executable.endsWith(".64")
    || (parts.at(-2) === "rvgl_linux" && !executable.endsWith(".exe"));
  return [isLinux ? "rvgl_linux" : "rvgl_win64", "rvgl_assets"];
}

export const getAutoPacks = (scanResult, installPath) => {
  
  const allPacks = scanResult?.contentPacks || [];

  let autoPacks = getLauncherSupportPacks(installPath);
  
  const game_files_pack = allPacks.find(p => p.name.toLowerCase() === "game_files");
  if (!game_files_pack || (!game_files_pack.useCars && !game_files_pack.useTracks)) {
    autoPacks.push("game_files");
  }
  return autoPacks;

}