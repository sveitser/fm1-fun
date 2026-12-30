#!/bin/sh
set -eu
cd "$(dirname "$0")"
base_revision=c191340ae6b302e0eb8bd5645d76b09b946ba83e
base_dir=${FM1_BASE_DIR:-.deps/fm1-base}
if [ ! -d "$base_dir/.git" ]; then
    mkdir -p "$(dirname "$base_dir")"
    git clone --no-checkout https://github.com/charlesvestal/fm1-base.git "$base_dir"
    git -C "$base_dir" checkout --detach "$base_revision"
    git -C "$base_dir" submodule update --init --recursive
fi
version=$(sed -n 's/^id_prefix = "FM-1_7831\([0-9][0-9]\)".*/\1/p' app/fm1.toml)
[ -n "$version" ] || { echo "app/fm1.toml: id_prefix must be FM-1_7831 and a version in two digits" >&2; exit 1; }
printf '#define APP_BUILD "v%s"\n' "${version#0}" > app/version_gen.h
python3 tools/make_samples.py sounds/animals app/samples_gen.h
exec python3 "$base_dir/tools/build.py" app "$@"
