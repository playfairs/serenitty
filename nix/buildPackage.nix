{ pkgs }:

pkgs.stdenv.mkDerivation {
  pname = "serenitty";
  version = "0.1.0";

  src = ../.;

  nativeBuildInputs = with pkgs; [
    meson
    ninja
    pkg-config
  ];

  buildPhase = ''
    meson setup build
    meson compile -C build
  '';

  installPhase = ''
    mkdir -p $out/bin
    cp build/serenitty $out/bin/
  '';
}