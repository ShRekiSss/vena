// Windows: the icon, and a manifest running the app as the user (an
// administrator helper does the SCSI pass-through to the download-mode disk,
// see src/windows_helper.rs) and declaring it DPI-aware, as resources of the
// executable.
fn main() {
    println!("cargo:rerun-if-changed=build.rs");
    println!("cargo:rerun-if-changed=windows/vena.ico");
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() != Ok("windows") {
        return;
    }
    let manifest = || {
        use embed_manifest::manifest::{DpiAwareness, ExecutionLevel};
        embed_manifest::new_manifest("VENA-Flash")
            .requested_execution_level(ExecutionLevel::AsInvoker)
            .dpi_awareness(DpiAwareness::PerMonitorV2)
    };
    let msvc = std::env::var("CARGO_CFG_TARGET_ENV").as_deref() == Ok("msvc");
    let mut res = winresource::WindowsResource::new();
    res.set_icon("windows/vena.ico")
        .set("FileDescription", "VENA-Flash")
        .set("ProductName", "VENA-Flash")
        // who made it and what the file is called: antivirus heuristics score a
        // nearly empty version resource as suspicious
        .set("CompanyName", "ShRekiSss")
        .set("LegalCopyright", "VENA-Flash, a rebrand of FirmWave (c) 2026 Wellington Saam, based on M-Flasher (c) 2026 Julius Vitkauskas. MIT License")
        .set("OriginalFilename", "VENA-Flash.exe")
        .set("InternalName", "vena-flash")
        .set("Comments", "https://github.com/ShRekiSss/vena");
    if msvc {
        // MSVC links the manifest as a resource; a GNU build gets it from embed-manifest below
        res.set_manifest(&manifest().to_string());
    }
    if let Err(e) = res.compile() {
        // the release builds (MSVC) need both; a cross-build without a resource
        // compiler (windres) gets the manifest alone
        if msvc {
            panic!("compiling the Windows resources: {e}");
        }
        println!("cargo:warning=no Windows resource compiler ({e}): the manifest only, no icon");
    }
    if !msvc {
        // GNU: mingw already links its own default manifest, and a second one makes the
        // loader fail ("multiple non-default manifests"); the app sets its DPI awareness at
        // startup instead (see main.rs). MSVC gets this one as a resource above.
        return;
    }
    embed_manifest::embed_manifest(manifest()).expect("embedding the manifest");
}
