use std::ffi::CString;
use std::os::raw::{c_char, c_int};

extern "C" {
    fn db3_c_main(argc: c_int, argv: *mut *mut c_char) -> c_int;
    fn exit(code: c_int) -> !;
}

pub fn run_backend(args: &[String]) -> ! {
    let mut cargs: Vec<CString> = Vec::new();
    let program = args.first().cloned().unwrap_or_else(|| "db3-1".to_string());
    cargs.push(CString::new(program).unwrap_or_else(|_| CString::new("db3-1").unwrap()));
    for arg in args.iter().skip(2) {
        if let Ok(c) = CString::new(arg.as_str()) {
            cargs.push(c);
        }
    }

    let mut argv: Vec<*mut c_char> = cargs
        .iter()
        .map(|s| s.as_ptr() as *mut c_char)
        .collect();
    argv.push(std::ptr::null_mut());
    let argc = (argv.len() - 1) as c_int;

    let code = unsafe { db3_c_main(argc, argv.as_mut_ptr()) };
    unsafe { exit(code) }
}
