use regex::Regex;
use serde::{Deserialize, Serialize};
use std::fs;
use std::io::{BufReader, Read};
use std::path::Path;
use sha2::{Digest, Sha256};

pub const SUPPORTED_RVGL_VERSION: &str = "23.1030a1";
pub const SUPPORTED_RVGL_WINDOWS_SHA256: &str =
    "2BE6A4D343F3EAD02BB40CE9FD2A707193CFB6160CCF4B59BB5D63F890D74B08";
pub const SUPPORTED_RVGL_LINUX_SHA256: &str =
    "9D1E25ED7435346CF150A01F6EF045D8D7EA9FE20B1E4440BDBC780B833185D1";

#[cfg(target_os = "linux")]
pub const SUPPORTED_RVGL_SHA256: &str = SUPPORTED_RVGL_LINUX_SHA256;

#[cfg(not(target_os = "linux"))]
pub const SUPPORTED_RVGL_SHA256: &str = SUPPORTED_RVGL_WINDOWS_SHA256;

#[derive(Serialize, Deserialize, Debug, Clone)]
#[serde(rename_all = "camelCase")]
pub struct ExecutableVerification {
    pub version: String,
    pub sha256: String,
}

#[derive(Serialize, Deserialize, Debug, Clone, PartialEq)]
#[serde(rename_all = "camelCase")]
pub enum InstallType {
    Classic,
    Launcher,
}

#[derive(Serialize, Deserialize, Debug, Clone, PartialEq)]
#[serde(rename_all = "camelCase")]
pub enum Pool {
    Stock,
    Dc,
    Custom,
}

#[derive(Serialize, Deserialize, Debug, Clone)]
#[serde(rename_all = "camelCase")]
pub struct ScanResult {
    pub install_type: InstallType,
    pub cars: Option<Vec<Car>>,
    pub tracks: Option<Vec<Track>>,
    pub content_packs: Option<Vec<ContentPack>>,
}

#[derive(Serialize, Deserialize, Debug, Clone)]
#[serde(rename_all = "camelCase")]
pub struct ContentPack {
    pub name: String,
    pub absolute_path: String,
    pub has_cars: bool,
    pub has_tracks: bool,
    #[serde(default)]
    pub has_other_content: bool,
    pub use_cars: bool,
    pub use_tracks: bool,
    pub cars: Vec<Car>,
    pub tracks: Vec<Track>,
}

#[derive(Serialize, Deserialize, Debug, Clone)]
#[serde(rename_all = "camelCase")]
pub struct Car {
    pub folder_name: String,
    pub name: String,
    pub rating: i32,
    pub obtain_method: i32,
    pub is_system_car: bool,
    pub has_valid_file: bool,
    pub carbox_filename: Option<String>,
    pub pool: Pool,
}

#[derive(Serialize, Deserialize, Debug, Clone)]
#[serde(rename_all = "camelCase")]
pub struct Track {
    pub folder_name: String,
    pub name: String,
    pub has_reversed: bool,
    pub track_length_normal: Option<f32>,
    pub track_length_reverse: Option<f32>,
    pub track_type: i32,
    pub difficulty: i32,
    pub has_valid_file: bool,
}

#[tauri::command]
pub fn scan_pack_folder(
    folder_path: String,
    use_cars: bool,
    use_tracks: bool,
) -> Result<ContentPack, String> {
    scan_pack_folder_sync(Path::new(&folder_path), use_cars, use_tracks)
}

#[tauri::command]
pub fn scan_install(executable_path: String) -> Result<ScanResult, String> {
    let exe_path = Path::new(&executable_path);
    verify_rvgl_executable_path(exe_path)?;

    // Path could be rvgl.exe or rvgl_win64 etc.
    let rvgl_root = exe_path
        .parent()
        .ok_or_else(|| format!("Could not determine the RVGL install directory for {}", executable_path))?;

    // Check for Launcher pattern: rvgl_root grandparent is "packs" ?
    // Wait, if it's "packs/rvgl_win64/rvgl.exe", then parent is "rvgl_win64", grandparent is "packs".
    // Or if it's in a pack folder directly: it could be any pack. Let's check grandparent.
    let mut is_launcher = false;
    let mut packs_dir = None;

    if let Some(grandparent) = rvgl_root.parent() {
        if let Some(grandparent_name) = grandparent.file_name() {
            if grandparent_name.to_ascii_lowercase() == "packs" {
                is_launcher = true;
                packs_dir = Some(grandparent);
            }
        }
    }

    if is_launcher {
        if let Some(packs_path) = packs_dir {
            let mut content_packs = Vec::new();
            if let Ok(entries) = fs::read_dir(packs_path) {
                for entry in entries.flatten() {
                    let path = entry.path();
                    if path.is_dir() && path.file_name().and_then(|n| n.to_str()).unwrap().to_ascii_lowercase() != "rvgl_assets" {
                        if let Some(name) = path.file_name().and_then(|n| n.to_str()) {
                            let cars_path = path.join("cars");
                            let levels_path = path.join("levels");

                            let has_cars = cars_path.is_dir();
                            let has_tracks = levels_path.is_dir();

                            let auto_enable_pack = name.to_ascii_lowercase() == "game_files" || name.to_ascii_lowercase() == "rvgl_dcpack";
                            let mut use_cars = false;
                            let mut use_tracks = false;
                            let mut cars = Vec::new();
                            let mut tracks = Vec::new();

                            if auto_enable_pack {
                                if has_cars {
                                    use_cars = true;
                                    cars = scan_cars_folder_sync(&cars_path);
                                }
                                if has_tracks {
                                    use_tracks = true;
                                    tracks = scan_levels_folder_sync(&levels_path);
                                }
                            }

                            content_packs.push(ContentPack {
                                name: name.to_string(),
                                absolute_path: path.to_string_lossy().to_string(),
                                has_cars,
                                has_tracks,
                                has_other_content: has_other_content(&path),
                                use_cars,
                                use_tracks,
                                cars,
                                tracks,
                            });
                        }
                    }
                }
            }

            return Ok(ScanResult {
                install_type: InstallType::Launcher,
                cars: None,
                tracks: None,
                content_packs: Some(content_packs),
            });
        }
    }

    // Classic pattern
    let cars_path = rvgl_root.join("cars");
    let levels_path = rvgl_root.join("levels");

    let mut cars = Vec::new();
    let mut tracks = Vec::new();

    if cars_path.is_dir() {
        cars = scan_cars_folder_sync(&cars_path);
    }
    if levels_path.is_dir() {
        tracks = scan_levels_folder_sync(&levels_path);
    }

    Ok(ScanResult {
        install_type: InstallType::Classic,
        cars: Some(cars),
        tracks: Some(tracks),
        content_packs: None,
    })
}

#[tauri::command]
pub fn verify_rvgl_executable(executable_path: String) -> Result<ExecutableVerification, String> {
    verify_rvgl_executable_path(Path::new(&executable_path))
}

pub fn verify_rvgl_executable_path(executable_path: &Path) -> Result<ExecutableVerification, String> {
    let file = fs::File::open(executable_path).map_err(|error| {
        format!(
            "Could not read selected RVGL executable {}: {}",
            executable_path.display(),
            error
        )
    })?;

    let mut reader = BufReader::new(file);
    let actual_sha256 = calculate_sha256(&mut reader).map_err(|error| {
        format!(
            "Could not hash selected RVGL executable {}: {}",
            executable_path.display(),
            error
        )
    })?;

    if actual_sha256 != SUPPORTED_RVGL_SHA256 {
        return Err(format!(
            "Unsupported RVGL executable. Expected RVGL {} with SHA-256 {}, but selected executable has SHA-256 {}.",
            SUPPORTED_RVGL_VERSION, SUPPORTED_RVGL_SHA256, actual_sha256
        ));
    }

    Ok(ExecutableVerification {
        version: SUPPORTED_RVGL_VERSION.to_string(),
        sha256: actual_sha256,
    })
}

fn calculate_sha256<R: Read>(mut reader: R) -> Result<String, std::io::Error> {
    let mut hasher = Sha256::new();
    let mut buffer = [0u8; 64 * 1024];

    loop {
        let bytes_read = reader.read(&mut buffer)?;
        if bytes_read == 0 {
            break;
        }

        hasher.update(&buffer[..bytes_read]);
    }

    Ok(hasher
        .finalize()
        .iter()
        .map(|byte| format!("{byte:02X}"))
        .collect::<String>())
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;

    #[test]
    fn extra_content_ignores_car_track_and_thumbnail_folders() {
        let path = std::env::temp_dir().join(format!("rvgl-pack-extras-{}", std::process::id()));
        for folder in ["cars", "levels", "GFX"] {
            fs::create_dir_all(path.join(folder)).expect("content folder should be created");
        }
        let content_only = scan_pack_folder_sync(&path, false, false).expect("pack should scan");
        assert!(!content_only.has_other_content);

        fs::create_dir(path.join("music")).expect("music folder should be created");
        let mixed = scan_pack_folder_sync(&path, false, false).expect("mixed pack should scan");
        assert!(mixed.has_other_content);
        assert!(mixed.has_cars && mixed.has_tracks);
        assert!(!mixed.use_cars && !mixed.use_tracks);

        fs::remove_dir(path.join("music")).expect("music folder should be removed");
        fs::write(path.join("README.txt"), "pack documentation").expect("readme should be created");
        let root_file = scan_pack_folder_sync(&path, false, false).expect("pack with root file should scan");
        assert!(root_file.has_other_content);

        for folder in ["cars", "levels", "GFX"] {
            fs::remove_dir(path.join(folder)).expect("empty content folder should be removed");
        }
        fs::remove_file(path.join("README.txt")).expect("readme should be removed");
        fs::remove_dir(path).expect("empty pack should be removed");
    }

    #[test]
    fn reads_track_length_from_pan_header() {
        let mut pan_data = vec![0u8; 12];
        pan_data[0..4].copy_from_slice(&44u32.to_le_bytes());
        pan_data[8..12].copy_from_slice(&149458.7f32.to_le_bytes());

        let length = read_track_length_from_bytes(&pan_data).expect("length should be present");

        assert!((length - 747.2935).abs() < 0.01);
    }

    #[test]
    fn ignores_pan_header_without_length_data() {
        let pan_data = vec![0u8; 12];

        assert_eq!(read_track_length_from_bytes(&pan_data), None);
    }

    #[test]
    fn calculates_sha256_for_file_contents() {
        let hash = calculate_sha256(Cursor::new(b"abc")).expect("hash should succeed");

        assert_eq!(
            hash,
            "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD"
        );
    }

    #[test]
    fn rejects_an_unsupported_executable_hash() {
        let path = std::env::temp_dir().join(format!(
            "rvgl-randomizer-invalid-executable-{}.exe",
            std::process::id()
        ));
        fs::write(&path, b"not an RVGL executable").expect("test executable should be written");

        let result = verify_rvgl_executable_path(&path);

        fs::remove_file(&path).expect("test executable should be removed");
        let error = result.expect_err("unsupported hash should be rejected");
        assert!(error.contains("Unsupported RVGL executable"));
    }
}

#[tauri::command]
pub fn scan_cars_folder(folder_path: String) -> Vec<Car> {
    scan_cars_folder_sync(Path::new(&folder_path))
}

#[tauri::command]
pub fn scan_levels_folder(folder_path: String) -> Vec<Track> {
    scan_levels_folder_sync(Path::new(&folder_path))
}

#[tauri::command]
pub fn check_profile_exists(executable_path: String, profile_name: String) -> bool {
    let exe_path = Path::new(&executable_path);
    if !exe_path.exists() {
        return false;
    }
    let rvgl_root = match exe_path.parent() {
        Some(p) => p,
        None => return false,
    };

    let mut is_launcher = false;
    let mut launcher_root = None;

    if let Some(grandparent) = rvgl_root.parent() {
        if let Some(grandparent_name) = grandparent.file_name() {
            if grandparent_name.to_ascii_lowercase() == "packs" {
                is_launcher = true;
                launcher_root = grandparent.parent();
            }
        }
    }

    let profiles_dir = if is_launcher {
        if let Some(lr) = launcher_root {
            lr.join("save").join("profiles")
        } else {
            return false;
        }
    } else {
        rvgl_root.join("profiles")
    };

    if !profiles_dir.is_dir() {
        return false;
    }

    if let Ok(entries) = fs::read_dir(profiles_dir) {
        for entry in entries.flatten() {
            if entry.path().is_dir() {
                if let Some(name) = entry.file_name().to_str() {
                    if name.eq_ignore_ascii_case(&profile_name) {
                        return true;
                    }
                }
            }
        }
    }

    false
}

fn has_other_content(folder_path: &Path) -> bool {
    let entries = match fs::read_dir(folder_path) {
        Ok(entries) => entries,
        Err(_) => return false,
    };
    entries.flatten().any(|entry| {
        !entry.path().is_dir()
            || !matches!(
                entry.file_name().to_string_lossy().to_ascii_lowercase().as_str(),
                "cars" | "levels" | "gfx"
            )
    })
}

fn scan_pack_folder_sync(
    folder_path: &Path,
    use_cars: bool,
    use_tracks: bool,
) -> Result<ContentPack, String> {
    if !folder_path.exists() {
        return Err(format!(
            "Pack folder does not exist: {}",
            folder_path.display()
        ));
    }

    if !folder_path.is_dir() {
        return Err(format!(
            "Pack path is not a directory: {}",
            folder_path.display()
        ));
    }

    let name = folder_path
        .file_name()
        .and_then(|n| n.to_str())
        .ok_or_else(|| format!("Could not determine pack name for {}", folder_path.display()))?
        .to_string();

    let cars_path = folder_path.join("cars");
    let levels_path = folder_path.join("levels");

    let has_cars = cars_path.is_dir();
    let has_tracks = levels_path.is_dir();

    let cars = if has_cars {
        scan_cars_folder_sync(&cars_path)
    } else {
        Vec::new()
    };

    let tracks = if has_tracks {
        scan_levels_folder_sync(&levels_path)
    } else {
        Vec::new()
    };

    Ok(ContentPack {
        name,
        absolute_path: folder_path.to_string_lossy().to_string(),
        has_cars,
        has_tracks,
        has_other_content: has_other_content(folder_path),
        use_cars: use_cars && has_cars,
        use_tracks: use_tracks && has_tracks,
        cars,
        tracks,
    })
}

fn scan_cars_folder_sync(folder_path: &Path) -> Vec<Car> {
    let mut cars = Vec::new();
    let system_cars = [
        "wincar", "wincar2", "wincar3", "wincar4", "trolley", "ufo", "q", "misc",
    ];

    let dir = match fs::read_dir(folder_path) {
        Ok(d) => d,
        Err(_) => return cars,
    };

    for entry in dir {
        if let Ok(entry) = entry {
            let path = entry.path();
            if path.is_dir() {
                if let Some(folder_name_str) = path.file_name().and_then(|n| n.to_str()) {
                    let folder_name = folder_name_str.to_string();
                    let is_system_car = system_cars
                        .iter()
                        .any(|c| c.eq_ignore_ascii_case(&folder_name));
                    let params_path = path.join("parameters.txt");

                    let mut name = folder_name.clone();
                    // -2 represents 'Unknown' according to the enum values discussed
                    let mut rating = -2;
                    let mut obtain_method = -2;
                    let has_valid_file = params_path.is_file();

                    let mut carbox_filename = if path.join("carbox.bmp").is_file() {
                        Some("carbox.bmp".to_string())
                    } else if path.join("box.bmp").is_file() {
                        Some("box.bmp".to_string())
                    } else {
                        None
                    };

                    if has_valid_file {
                        if let Ok(bytes) = fs::read(&params_path) {
                            let contents = String::from_utf8_lossy(&bytes);
                            for raw_line in contents.lines() {
                                let trimmed_full = raw_line.trim();

                                // Check for commented ;)TCARBOX config
                                if carbox_filename.is_none() && trimmed_full.starts_with(";)") {
                                    let stripped = trimmed_full.trim_start_matches(|c| c == ';' || c == ')').trim();
                                    if let Some(val) = parse_param_value(stripped, "TCARBOX") {
                                        carbox_filename = Some(val.trim_matches(|c| c == '"' || c == '\'').to_string());
                                    }
                                }

                                let line = trimmed_full.split(';').next().unwrap_or("").trim();
                                if line.is_empty() {
                                    continue;
                                }

                                if let Some(n) = parse_param_value(line, "Name") {
                                    name = n.trim_matches(|c| c == '"' || c == '\'').to_string();
                                } else if let Some(r) = parse_param_value(line, "Rating") {
                                    if let Ok(val) = r.parse::<i32>() {
                                        rating = val;
                                    }
                                } else if let Some(o) = parse_param_value(line, "Obtain") {
                                    if let Ok(val) = o.parse::<i32>() {
                                        obtain_method = val;
                                    }
                                }
                            }
                        }
                    }

                    let pool = match folder_name.to_lowercase().as_str() {
                        "rc" | "mite" | "phat" | "moss" | "mud" | "beatall" | "volken" | "tc6" | "dino" | "candy" | "gencar" | "tc4" | "mouse" | "flag" | "tc2" | "r5" | "tc5" | "sgt" | "tc3" | "adeon" | "fone" | "tc1" | "rotor" | "cougar" | "sugo" | "toyeca" | "amw" | "panga" => Pool::Stock,
                        "bigvolt" | "bossvolt" | "jg6rc" | "tc12" | "tc10" | "tc8" | "tc11" | "tc9" | "jg1jg7" | "tc7" | "jg3loco" | "jg4snw35" | "jg5purpxl" | "jg2fulonx" => Pool::Dc,
                        _ => Pool::Custom,
                    };

                    cars.push(Car {
                        folder_name,
                        name,
                        rating,
                        obtain_method,
                        is_system_car,
                        has_valid_file,
                        carbox_filename,
                        pool,
                    });
                }
            }
        }
    }

    let stock_cars_order = [
        "RC Bandit", "Dust Mite", "Phat Slug", "Col. Moss", "Harvester", "Dr. Grudge", 
        "Volken Turbo", "Sprinter XL", "RC San", "Candy Pebbles", "Genghis Kar", "Aquasonic", 
        "Mouse", "Evil Weasel", "Panga TC", "R6 Turbo", "NY 54", "Bertha Ballistics", 
        "Pest Control", "Adeon", "Pole Poz", "Zipper", "Rotor", "Cougar", "Humma", 
        "Toyeca", "AMW", "Panga"
    ];

    cars.sort_by(|a, b| {
        let a_idx = stock_cars_order.iter().position(|&c| c.eq_ignore_ascii_case(&a.name));
        let b_idx = stock_cars_order.iter().position(|&c| c.eq_ignore_ascii_case(&b.name));

        match (a_idx, b_idx) {
            (Some(ai), Some(bi)) => ai.cmp(&bi),
            (Some(_), None) => std::cmp::Ordering::Less,
            (None, Some(_)) => std::cmp::Ordering::Greater,
            (None, None) => a.rating.cmp(&b.rating).then(a.name.to_lowercase().cmp(&b.name.to_lowercase())),
        }
    });
    cars
}

fn scan_levels_folder_sync(folder_path: &Path) -> Vec<Track> {
    let mut tracks = Vec::new();
    let name_re = Regex::new(r#"(?i)\bNAME\b\s*(?:=|\s+)\s*(?:"([^"]+)"|'([^']+)'|(.+))"#).unwrap();

    let dir = match fs::read_dir(folder_path) {
        Ok(d) => d,
        Err(_) => return tracks,
    };

    for entry in dir {
        if let Ok(entry) = entry {
            let path = entry.path();
            if path.is_dir() {
                if let Some(folder_name_str) = path.file_name().and_then(|n| n.to_str()) {
                    let folder_name = folder_name_str.to_string();
                    let has_reversed = path.join("reversed").is_dir();
                    let inf_path = path.join(format!("{}.inf", folder_name));
                    let normal_pan_path = path.join(format!("{}.pan", folder_name));
                    let reverse_pan_path =
                        path.join("reversed").join(format!("{}.pan", folder_name));
                    let has_valid_file = inf_path.is_file();
                    let track_length_normal = read_track_length(&normal_pan_path);
                    let track_length_reverse = if has_reversed {
                        read_track_length(&reverse_pan_path)
                    } else {
                        None
                    };

                    let mut name = folder_name.clone();
                    let mut track_type = None;
                    let mut difficulty = 0;

                    if has_valid_file {
                        if let Ok(bytes) = fs::read(&inf_path) {
                            let contents = String::from_utf8_lossy(&bytes);
                            for raw_line in contents.lines() {
                                let line = raw_line.split(';').next().unwrap_or("").trim();
                                if line.is_empty() {
                                    continue;
                                }

                                if line.to_uppercase().starts_with("NAME") {
                                    if let Some(caps) = name_re.captures(line) {
                                        if let Some(m) = caps.get(1) {
                                            name = m.as_str().trim().to_string();
                                        } else if let Some(m) = caps.get(2) {
                                            name = m.as_str().trim().to_string();
                                        } else if let Some(m) = caps.get(3) {
                                            name = m.as_str().trim().to_string();
                                        }
                                    }
                                } else if let Some(val) = parse_param_value(line, "DIFFICULTY") {
                                    if let Ok(d) = val.parse::<i32>() {
                                        difficulty = d;
                                    }
                                } else if let Some(val) = parse_param_value(line, "GAMETYPE") {
                                    if let Ok(t) = val.parse::<i32>() {
                                        track_type = Some(t);
                                    }
                                }
                            }
                        }
                    }

                    // Compute final track type with fallbacks
                    let final_track_type = match track_type {
                        Some(t) => t,
                        None => {
                            let lower_folder = folder_name.to_lowercase();
                            if ["bot_bat", "muse_bat", "nhood1_battle", "markar"]
                                .contains(&lower_folder.as_str())
                            {
                                1
                            } else if lower_folder == "stunts" {
                                2
                            } else if lower_folder == "frontend" {
                                3
                            } else if lower_folder == "intro" {
                                4  
                            } else {
                                0 // default race
                            }
                        }
                    };

                    match folder_name.to_lowercase().as_str() {
                        "nhood1" => { name = "Toys in the Hood 1".to_string(); difficulty = 1; },
                        "market2" => { name = "Supermarket 2".to_string(); difficulty = 1; },
                        "muse2" => { name = "Museum 2".to_string(); difficulty = 1; },
                        "garden1" => { name = "Botanical Garden".to_string(); difficulty = 1; },
                        "roof" => { name = "Rooftops".to_string(); difficulty = 2; },
                        "toylite" => { name = "Toy World 1".to_string(); difficulty = 2; },
                        "wild_west1" => { name = "Ghost Town 1".to_string(); difficulty = 2; },
                        "toy2" => { name = "Toy World 2".to_string(); difficulty = 2; },
                        "nhood2" => { name = "Toys in the Hood 2".to_string(); difficulty = 3; },
                        "ship1" => { name = "Toytanic 1".to_string(); difficulty = 3; },
                        "muse1" => { name = "Museum 1".to_string(); difficulty = 3; },
                        "market1" => { name = "Supermarket 1".to_string(); difficulty = 4; },
                        "wild_west2" => { name = "Ghost Town 2".to_string(); difficulty = 4; },
                        "ship2" => { name = "Toytanic 2".to_string(); difficulty = 4; },
                        _ => {}
                    }

                    tracks.push(Track {
                        folder_name,
                        name,
                        has_reversed,
                        track_length_normal,
                        track_length_reverse,
                        track_type: final_track_type,
                        difficulty,
                        has_valid_file,
                    });
                }
            }
        }
    }

    let stock_tracks_order = [
        "nhood1", "market2", "muse2", "garden1", "roof", "toylite", "wild_west1",
        "toy2", "nhood2", "ship1", "muse1", "market1", "wild_west2", "ship2"
    ];

    tracks.sort_by(|a, b| {
        let a_idx = stock_tracks_order.iter().position(|&t| t.eq_ignore_ascii_case(&a.folder_name));
        let b_idx = stock_tracks_order.iter().position(|&t| t.eq_ignore_ascii_case(&b.folder_name));

        match (a_idx, b_idx) {
            (Some(ai), Some(bi)) => ai.cmp(&bi),
            (Some(_), None) => std::cmp::Ordering::Less,
            (None, Some(_)) => std::cmp::Ordering::Greater,
            (None, None) => a.name.to_lowercase().cmp(&b.name.to_lowercase()),
        }
    });
    tracks
}

fn read_track_length(path: &Path) -> Option<f32> {
    let bytes = fs::read(path).ok()?;

    read_track_length_from_bytes(&bytes)
}

fn read_track_length_from_bytes(bytes: &[u8]) -> Option<f32> {
    // RVGL stores the track length at byte offset 8 in the .pan header. The
    // value is in internal units and the game converts it to meters by
    // dividing by 200. The first header word is used as a presence guard.
    if bytes.len() < 12 {
        return None;
    }

    let header_guard = u32::from_le_bytes(bytes[0..4].try_into().ok()?);
    if header_guard == 0 {
        return None;
    }

    let raw_length = f32::from_le_bytes(bytes[8..12].try_into().ok()?);
    Some(raw_length / 200.0)
}

fn parse_param_value<'a>(line: &'a str, key: &str) -> Option<&'a str> {
    // Splits by ':' or '='
    let parts: Vec<&str> = line.splitn(2, |c| c == ':' || c == '=').collect();
    if parts.len() == 2 {
        if parts[0].trim().eq_ignore_ascii_case(key) {
            return Some(parts[1].trim());
        }
    } else {
        // Space separated
        let parts: Vec<&str> = line.split_whitespace().collect();
        if parts.len() >= 2 && parts[0].eq_ignore_ascii_case(key) {
            // Find the start index of the second token to preserve all trailing content
            let val_idx = line.find(parts[1]).unwrap();
            return Some(line[val_idx..].trim());
        }
    }
    None
}
