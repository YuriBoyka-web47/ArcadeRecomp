#!/usr/bin/env bash
# Makes the internal Windows test package from a pilot built by pilot_04a1.sh:
#   bash scripts/stage_pilot.sh Pilot-04A1-XXXXXX ["/absolute/path/to/dino.zip"]
# Only the files named in pilot_package_files.txt go in, with the notices and the source of the commit the pilot
# was built from. The ZIP made is unpacked again and checked there. A dino.zip is only read, for the 600-frame test.
# The package is for the testers: it never goes into Git and is not a release.
set -euo pipefail
die() { echo "STOP: $*" >&2; exit 1; }
[[ ${MSYSTEM:-} == UCRT64 ]] || die "Use MSYS2 UCRT64."
cd -P "$(dirname "$0")/.."
[[ ${PWD,,} == */"version 3/source" ]] || die "Run only in version 3/Source."
for tool in git objdump cygpath python3 sha256sum; do
    command -v "$tool" >/dev/null || die "Missing developer tool: $tool"
done
[[ $(git branch --show-current) == yuri/alpha-4 ]] || die "Expected yuri/alpha-4."
project=$(cd -P .. && pwd)
notices=/ucrt64/share/licenses
windows=$(cygpath -u "${SYSTEMROOT:-C:/Windows}")
[[ ${1:-} =~ ^Pilot-04A1-[[:alnum:]]{6}$ ]] || die "Name the pilot folder: Pilot-04A1-XXXXXX (folder name only)."
pilot="$project/$1"
[[ -d $pilot && ! -L $pilot ]] || die "No such pilot folder: $pilot"
zip=
if (( $# > 1 )); then
    [[ $# == 2 && $2 == /* && ${2,,} == */dino.zip ]] || die "Supply an absolute UCRT64 path to dino.zip."
    zip=$(cygpath -am "$2")
fi

# The programs must come from the source that is packed with them.
[[ -s "$pilot/build.txt" ]] || die "$1 has no build.txt: make a new pilot with pilot_04a1.sh."
commit=$(sed -n 's/^commit=//p' "$pilot/build.txt")
[[ $commit =~ ^[0-9a-f]{40}$ ]] || die "build.txt names no commit."
grep -qx 'source=clean' "$pilot/build.txt" || die "$1 was built from changed source: commit, then build again."
git cat-file -e "$commit^{commit}" || die "Commit $commit is not in this checkout."
git diff --quiet "$commit" -- cps2recomp neogeo-launcher || die "The source changed since $1 was built."

out=$(mktemp -d "$project/Package-04A1-XXXXXX")
root="$out/ArcadeLauncher"
mkdir "$root"
while IFS='|' read -r kind from to; do
    kind=$(xargs <<< "$kind"); from=$(sed 's/^ *//; s/ *$//' <<< "$from"); to=$(sed 's/^ *//; s/ *$//' <<< "$to")
    [[ -n $kind && $kind != \#* ]] || continue
    case $kind in
        pilot) from="$pilot/$from";;
        repo) from="$PWD/$from";;
        ucrt) from="$notices/$from";;
        *) die "Unknown kind in the file list: $kind";;
    esac
    [[ $to != /* && $to != *..* && -n $to ]] || die "Bad place in the file list: $to"
    [[ -f $from && ! -L $from && -s $from ]] || die "Missing file: $from"
    [[ ! -e "$root/$to" ]] || die "Named twice in the file list: $to"
    mkdir -p "$(dirname "$root/$to")"
    cp "$from" "$root/$to"
done < scripts/pilot_package_files.txt

# Every library in the pilot must be on the list too: pilot_04a1.sh followed the imports.
while IFS= read -r dll; do
    [[ -f "$root/$dll" ]] || die "$dll is needed but not in pilot_package_files.txt."
done < <(cd "$pilot" && find . -maxdepth 2 -iname '*.dll' | sed 's|^\./||')
git archive --format=zip --prefix=ArcadeRecomp/ -o "$root/source/ArcadeRecomp-source.zip" "$commit"

# Nothing of the builder in the programs: no home folder, no checkout path.
home=$(cygpath -am "$HOME"); here=$(cygpath -am "$project")
for private in "$home" "${home//\//\\}" "$HOME/" "$here" "${here//\//\\}" "$project"; do
    if hit=$(cd "$root" && grep -rlaF -- "$private" .); then die "A private path is in: $hit"; fi
done
# Nothing of a game or a player in the source archive.
if hit=$(git ls-tree -r --name-only "$commit" | grep -iE '\.(zip|7z|rar|neo|chd|rom|bin|sav|state|exe|dll)$|(^|/)(roms?|user)/'); then
    die "Not for a package, but in the source: $hit"
fi

# The same files give the same ZIP: sorted, dated as the commit.
name="ArcadeLauncher-04A1-test-${commit:0:7}"
python3 - "$out" "$name.unchecked" "$(git show -s --format=%ct "$commit")" <<'PY'
import os, sys, time, zipfile
out, name, when = sys.argv[1], sys.argv[2], time.gmtime(int(sys.argv[3]))[:6]
files = sorted(os.path.relpath(os.path.join(d, f), out).replace(os.sep, "/")
               for d, _, names in os.walk(os.path.join(out, "ArcadeLauncher")) for f in names)
with zipfile.ZipFile(os.path.join(out, name), "w") as z:
    for f in files:
        info = zipfile.ZipInfo(f, when)
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o644 << 16
        with open(os.path.join(out, f), "rb") as data:
            z.writestr(info, data.read(), compresslevel=9)
print(f"{len(files)} files packed")
PY
rm -r -- "$root"

# From here on only the ZIP counts: unpacked as a tester does, run without the developer's PATH. It gets its name
# when it has passed.
try="$out/checked copy"
python3 -m zipfile -e "$out/$name.unchecked" "$try"
cd "$try/ArcadeLauncher"
chmod +x arcade-launcher.exe
run() { PATH="$windows/System32:$windows" ./arcade-launcher.exe --ag-cps "$@"; }
run check > "$out/check.log" 2>&1 || die "The packed module does not load. See $out/check.log"
grep -Fq 'Arcade Games: interpreter module loaded (dino v1)' "$out/check.log" || die "No module startup confirmation. See $out/check.log"
echo "PASS: the packed module loads."
if [[ -n $zip ]]; then
    run test "$zip" > "$out/smoke.log" 2>&1 || die "ZIP or interpreter test failed. See $out/smoke.log"
    grep -Eq '^600 frames in .*\(cpu: interp\)' "$out/smoke.log" || die "600 interpreter frames not confirmed."
    echo "PASS: 600 offline interpreter frames from the package."
fi
cd "$out"
rm -r -- "$try"
mv "$name.unchecked" "$name.zip"
sha256sum "$name.zip" | tee "$name.zip.sha256"
echo "Package: $out/$name.zip"
echo "For the testers only: not a release, never into Git."
