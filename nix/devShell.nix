{ pkgs }:

pkgs.mkShell {
  packages = with pkgs; [
    meson
    ninja
    pkg-config
    gcc
    gdb
    git
  ];
}