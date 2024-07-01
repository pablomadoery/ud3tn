{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-23.11";
  };

  outputs = { self, nixpkgs }: {

    apps.x86_64-linux.default = {
      type = "app";
      program = "${self.packages.x86_64-linux.ud3tn}/bin/ud3tn";
    };

    packages.x86_64-linux =
      let
        pkgs = import nixpkgs { system = "x86_64-linux"; };
      in
      import ./nix/packages.nix { inherit pkgs; };

    devShells.x86_64-linux.default =
      let
        pkgs = import nixpkgs { system = "x86_64-linux"; };
      in
      pkgs.mkShell {

        hardeningDisable = [ "all" ];

        packages = with self.packages.x86_64-linux; with pkgs; [
          # self
          pyd3tn
          python-ud3tn-utils
          ud3tn
          # nixpkgs
          clang-tools
          gdb
          llvmPackages.libcxxClang
          nixpkgs-fmt
          protobuf
          python3Packages.flake8
          python3Packages.pip
          python3Packages.protobuf
          python3Packages.pytest
          python3Packages.setuptools
          sqlite
        ];
      };

    formatter.x86_64-linux = nixpkgs.legacyPackages.x86_64-linux.nixpkgs-fmt;
  };
}
