# Build cache separated by source directory so the Blood store never binds two projects.
project="$PWD"
token=$(printf '%s' "$project" | shasum -a 256 | cut -c1-16)
: "${BQT_CACHE:=${TMPDIR:-/tmp}/bloodqt-$UID-$token}"
mkdir -p -m 700 "$BQT_CACHE"
scratch=$(cd "$BQT_CACHE" && pwd -P)
export BQT_CACHE="$scratch"
: "${QT_ROOT:=$scratch/sdk}"
export QT_ROOT
export PATH="$scratch/toolchain:$PATH"
export XDG_CACHE_HOME="$scratch/cache" BLOOD_OFFLINE=1
export BLOOD_DB="$scratch/db"
