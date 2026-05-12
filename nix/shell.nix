# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0

{ pkgs, self, ... }:

pkgs.mkShell {

  # warning: _FORTIFY_SOURCE requires compiling with optimization (-O) [-Wcpp]
  hardeningDisable = [ "fortify" ];

  # Derive build inputs from custom packages
  inputsFrom = with self.packages.${pkgs.stdenv.hostPlatform.system}; [
    pyd3tn
    python-ud3tn-utils
    ud3tn
    mkdocs-html
  ];

  # Prepare a virtual python enviroment for development
  venvDir = "./.venv";
  buildInputs = with pkgs.python3Packages; [
    python
    venvShellHook
  ];
  postVenvCreation = ''
    unset SOURCE_DATE_EPOCH
    pip install -e ./pyd3tn
    pip install -e ./python-ud3tn-utils
  '';
  postShellHook = "unset SOURCE_DATE_EPOCH";

  packages =
    with pkgs;
    [
      clang-tools
      cppcheck
      jansson
      llvmPackages.libcxxClang
      nixpkgs-fmt
      pandoc
      protobuf
      protoc-gen-doc
      python3Packages.flake8
      python3Packages.pytest
      python3Packages.pytest-asyncio
      sqlite
    ]
    ++ lib.optional (stdenv.isLinux) gdb;
}
