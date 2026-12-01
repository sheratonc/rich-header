//! rust_min.rs: a freestanding Rust program for the rich-header tests.
//!
//! build.cmd links it twice: with link.exe, which writes a Rich header, and
//! with rust-lld, which does not. It has no imports and no C runtime, so the
//! two images differ only in what the linkers add.

#![no_std]
#![no_main]

#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    loop {}
}

#[no_mangle]
pub extern "C" fn start() -> u32 {
    42
}
