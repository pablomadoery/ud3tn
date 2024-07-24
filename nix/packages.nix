# SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0

{ pkgs, ... }:

rec {
  ud3tn = pkgs.stdenv.mkDerivation {
    pname = "ud3tn";
    version = "0.14.0-rc1";

    src = pkgs.lib.sourceByRegex ../. [
      "Makefile"
      "^components.*"
      "^external.*"
      "^generated.*"
      "^include.*"
      "^mk.*"
    ];

    buildInputs = [
      pkgs.sqlite
    ];

    buildPhase = ''
      make type=release optimize=yes -j $NIX_BUILD_CORES ud3tn
    '';

    installPhase = ''
      mkdir -p $out/bin
      cp build/posix/ud3tn $out/bin/
    '';
  };

  pyd3tn = with pkgs.python3Packages; buildPythonPackage {
    name = "pyd3tn";
    src = ../pyd3tn;
    format = "pyproject";
    nativeBuildInputs = [ setuptools ];
    propagatedBuildInputs = [ cbor2 ];
  };

  python-ud3tn-utils = with pkgs.python3Packages; buildPythonPackage {
    name = "python-ud3tn-utils";
    src = ../python-ud3tn-utils;
    format = "pyproject";
    nativeBuildInputs = [ setuptools ];
    propagatedBuildInputs = [ cbor2 protobuf pyd3tn ];
  };
}
