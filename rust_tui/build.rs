fn main() {
    println!("cargo:rerun-if-changed=../c_cli/dataframetable3.c");
    println!("cargo:rerun-if-changed=../c_cli/gdt/gdt_core.h");
    println!("cargo:rerun-if-changed=../c_cli/gdt/gdt_records.h");
    println!("cargo:rerun-if-changed=../c_cli/gdt/gdt_codec.h");
    println!("cargo:rerun-if-changed=../c_cli/gdt/gdt_console.h");

    let mut build = cc::Build::new();
    build
        .file("../c_cli/dataframetable3.c")
        .include("../c_cli")
        .define("main", "db3_c_main")
        .define("_CRT_SECURE_NO_WARNINGS", None);

    if std::env::var("CARGO_CFG_TARGET_ENV").unwrap_or_default() == "msvc" {
        build.flag_if_supported("/std:c11");
        build.flag_if_supported("/Zc:preprocessor");
        build.flag_if_supported("/utf-8");
        build.flag_if_supported("/Gy");
        build.flag_if_supported("/O2");
    } else {
        build.flag_if_supported("-std=gnu11");
        build.flag_if_supported("-D_FILE_OFFSET_BITS=64");
        build.flag_if_supported("-O2");
    }

    build.compile("db3backend");
}
