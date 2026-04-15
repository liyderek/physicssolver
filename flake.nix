{
  description = "TI-84 dev";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    nix-ld.url = "github:Mic92/nix-ld";
  };

  outputs = { self, nixpkgs, nix-ld }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in {
      devShells.${system}.default = pkgs.mkShell {
        packages = [
          pkgs.gnumake
          pkgs.git
          pkgs.unzip
          pkgs.ncurses
        ];

        NIX_LD = pkgs.lib.fileContents "${pkgs.stdenv.cc}/nix-support/dynamic-linker";
        NIX_LD_LIBRARY_PATH = pkgs.lib.makeLibraryPath [
          pkgs.ncurses
          pkgs.zlib
        ];

        shellHook = ''
          export CEDEV="$PWD/CEdev"
          export PATH="$CEDEV/bin:$PATH"
        '';
      };
    };
}