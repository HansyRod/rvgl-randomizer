import { spawnSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const uiRoot = fileURLToPath(new URL("../", import.meta.url));
const repoRoot = fileURLToPath(new URL("../../", import.meta.url));
const tauriArgs = process.argv.slice(2);

function run(command, args, options) {
  const result = spawnSync(command, args, { stdio: "inherit", ...options });
  if (result.error) throw result.error;
  if (result.status !== 0) process.exit(result.status ?? 1);
  return result.stdout;
}

try {
  run(process.execPath, [process.env.npm_execpath, "run", "tauri", "--", "build", ...tauriArgs], {
    cwd: uiRoot,
  });

  // Keep explicit Tauri options available for single-platform builds.
  if (process.platform === "win32" && tauriArgs.length === 0) {
    const gitOptions = { cwd: repoRoot, stdio: ["ignore", "pipe", "inherit"] };
    const tracked = run("git", ["ls-files", "-z", "--recurse-submodules"], gitOptions);
    const untracked = run("git", ["ls-files", "-z", "--others", "--exclude-standard"], gitOptions);

    console.log("Building Linux packages in WSL...");
    run("wsl.exe", ["--cd", repoRoot, "--exec", "bash", "ui/scripts/release-linux.sh"], {
      input: Buffer.concat([tracked, untracked]),
      stdio: ["pipe", "inherit", "inherit"],
    });
  }
} catch (error) {
  console.error(`Release build failed: ${error.message}`);
  process.exitCode = 1;
}
