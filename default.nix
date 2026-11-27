{
  stdenv,
  gcc,
}:
stdenv.mkDerivation {
  pname = "mfetch";
  version = "0.1.0";

  src = ./.;

  buildInputs = [ gcc ];

  buildPhase = ''
    gcc -O2 mfetch.c -o mfetch
  '';

  installPhase = ''
    mkdir -p $out/bin
    cp mfetch $out/bin/
  '';
}
