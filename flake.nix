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
      import ./nix/shell.nix { pkgs = pkgs.extend self.overlays.default; };

    formatter.x86_64-linux = nixpkgs.legacyPackages.x86_64-linux.nixpkgs-fmt;

    overlays.default = final: prev: {
      inherit (self.packages.${final.system}) ud3tn pyd3tn python-ud3tn-utils;
    };
  };
}
