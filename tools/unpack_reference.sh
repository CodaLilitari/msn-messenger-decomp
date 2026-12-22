#!/usr/bin/env bash
# Unpack the original installers for study. Nothing from them is run, and the results must never be committed.
#
#   tools/unpack_reference.sh
#
# Put the six archives named in tools/verify_reference.py into reference/downloads/ first. The files end
# up in reference/extracted/, where that script and tools/check_export_parity.py look for them. Both
# folders are ignored by git. Needs 7z (p7zip-full) and cabextract.
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
from=$root/reference/downloads
to=$root/reference/extracted
for tool in 7z cabextract; do
    command -v "$tool" > /dev/null || { echo "$tool is not installed. On Debian and Ubuntu: apt install p7zip-full cabextract" >&2; exit 2; }
done

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# unpack ARCHIVE FOLDER INSTALLER...
unpack() {
    local archive=$1 folder=$to/$2 step=0 installer msi cab cabs
    shift 2
    if [[ ! -f $from/$archive ]]; then
        echo "Skipping $archive, which is not in reference/downloads/."
        return
    fi
    rm -rf "${work:?}"/*
    7z x -y -o"$work/zip" "$from/$archive" > /dev/null
    mkdir -p "$folder"
    for installer in "$@"; do
        step=$((step + 1))
        msi=$(find "$work/zip" -name "$installer" -print -quit)
        [[ -n $msi ]] || { echo "$archive does not contain $installer." >&2; exit 1; }
        if [[ $installer == *.exe ]]; then # A small program with the installer inside
            7z x -y -o"$work/exe$step" "$msi" > /dev/null
            msi=$work/exe$step/MsnMsgs.msi
        fi
        7z x -y -o"$work/msi$step" "$msi" > /dev/null
        # 7z leaves the program files in a cabinet, or unpacks that too when the installer holds little else
        cabs=0
        while IFS= read -r -d '' cab; do
            cabextract -q -d "$folder" "$cab"
            cabs=1
        done < <(find "$work/msi$step" -name '*.cab' -print0)
        ((cabs)) || find "$work/msi$step" -maxdepth 1 -type f ! -name '!*' ! -name '[[]*' ! -name 'Binary.*' ! -name 'Icon.*' \
            -exec cp {} "$folder/" \;
    done
    echo "Unpacked $archive: $(find "$folder" -type f | wc -l) files"
}

unpack msn-5.0.0540.zip msn-5.0.0540 MsnMessenger5.0.0540.msi
unpack msn-6.2.0205.zip msn-6.2.0205/files SetupDl.exe
unpack msn-7.5.0324.zip msn-7.5.0324/files Install_MSN_Messenger.exe
unpack wlm-8.5.1302.zip wlm-8.5.1302/files wlmsetup.msi
unpack wlm-14.0.8117.zip wlm-14.0.8117/files Messenger.msi
unpack wlm-16.4.3528-core.zip wlm-16.4.3528-core/files Messenger.msi pimt.msi
