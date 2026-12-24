#!/bin/sh
# Builds both variants into build/: stone-face.pbw and stone-button.pbw. Extra text goes at the top of variant.h.
cd "$(dirname "$0")" && mkdir -p build
one() {   # folder, name, uuid, FACE
  d=build/$1; rm -rf "$d"; mkdir -p "$d"; cp -R src wscript "$d/"
  sed -e "s/@SLUG@/$1/; s/@NAME@/$2/; s/@UUID@/$3/" package.template.json > "$d/package.json"
  printf '#define FACE %s\n%s\n' "$4" "$EXTRA" > "$d/src/c/variant.h"
  (cd "$d" && $HOME/.local/bin/pebble build > log.txt 2>&1) || { cat "$d/log.txt"; return 1; }
  cp "$d/build/$1.pbw" build/
}
one stone-face "Stone Face" 12e7830c-cd7a-4e23-95f2-9a0dfc0b6b1e 1 & a=$!
one stone-button "Stone Button" e3a8e0c1-7c87-4667-9380-d99c53ed5266 0 & b=$!
wait $a && wait $b
