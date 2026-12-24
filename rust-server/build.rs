fn main() {
    println!("cargo:rerun-if-changed=../contract/nanogram.proto");
    prost_build::compile_protos(&["../contract/nanogram.proto"], &["../contract"])
        .expect("compile nanogram.proto");
}
