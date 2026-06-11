#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "${script_dir}/.." && pwd)"
mpq_tool="${repo_root}/tools/mpq_tool"
site_download_dir="${repo_root}/site/public/downloads"

if [[ ! -x "${mpq_tool}" ]]; then
    echo "Missing executable MPQ tool: ${mpq_tool}" >&2
    exit 1
fi

require_staged_file() {
    local stage_dir="$1"
    local rel="$2"

    if [[ ! -f "${stage_dir}/${rel}" ]]; then
        echo "Required staged patch file is missing: ${rel}" >&2
        exit 1
    fi
}

verify_gameplay_stage() {
    local stage_dir="$1"

    if [[ -d "${stage_dir}/Interface/FrameXML" ]]; then
        echo "Refusing to pack Interface/FrameXML overrides; stock 3.3.5 clients reject them as corrupt" >&2
        exit 1
    fi

    if [[ -d "${stage_dir}/Interface/AddOns" ]]; then
        echo "Refusing to pack gameplay AddOns; NightScape gameplay must be implemented by server systems, DBC/client patches, or TSWoW modules." >&2
        exit 1
    fi
}

verify_locale_stage() {
    local stage_dir="$1"

    if [[ -d "${stage_dir}/Interface/FrameXML" ]]; then
        echo "Refusing to pack Interface/FrameXML overrides; stock 3.3.5 clients reject them as corrupt" >&2
        exit 1
    fi

    if [[ -d "${stage_dir}/Interface/AddOns" ]]; then
        echo "Refusing to pack locale AddOns; custom UI must load through the gameplay patch" >&2
        exit 1
    fi
}

verify_archive() {
    local stage_dir="$1"
    local output_mpq="$2"
    local verify_dir
    verify_dir="$(mktemp -d "${TMPDIR:-/tmp}/private-server-x-patch-verify.XXXXXX")"

    while IFS= read -r -d '' source_file; do
        local rel="${source_file#${stage_dir}/}"
        local archive_path="${rel//\//\\}"
        local extracted="${verify_dir}/${rel}"
        mkdir -p "$(dirname "${extracted}")"
        "${mpq_tool}" extract "${output_mpq}" "${archive_path}" "${extracted}" >/dev/null

        if ! cmp -s "${source_file}" "${extracted}"; then
            echo "Verification failed for ${rel}" >&2
            rm -rf "${verify_dir}"
            exit 1
        fi
    done < <(find "${stage_dir}" -type f -print0 | sort -z)

    rm -rf "${verify_dir}"
}

pack_patch() {
    local kind="$1"
    local stage_dir="$2"
    local output_mpq="$3"

    if [[ ! -d "${stage_dir}" ]]; then
        echo "Missing patch staging directory: ${stage_dir}" >&2
        exit 1
    fi

    if [[ "${kind}" == "gameplay" ]]; then
        verify_gameplay_stage "${stage_dir}"
    else
        verify_locale_stage "${stage_dir}"
        if [[ -e "${stage_dir}/Interface/GlueXML/AccountLogin.lua" || -e "${stage_dir}/Interface/GlueXML/AccountLogin.xml" ]]; then
            require_staged_file "${stage_dir}" "Interface/GlueXML/AccountLogin.lua"
            require_staged_file "${stage_dir}" "Interface/GlueXML/AccountLogin.xml"
        fi
        if [[ -e "${stage_dir}/Interface/GlueXML/CharacterCreate.lua" || -e "${stage_dir}/Interface/GlueXML/CharacterCreate.xml" ]]; then
            require_staged_file "${stage_dir}" "Interface/GlueXML/CharacterCreate.lua"
            require_staged_file "${stage_dir}" "Interface/GlueXML/CharacterCreate.xml"
        fi
        require_staged_file "${stage_dir}" "DBFilesClient/LoadingScreens.dbc"
        require_staged_file "${stage_dir}" "Interface/Glues/LoadingScreens/LoadScreenDungeon.blp"
        require_staged_file "${stage_dir}" "Interface/Glues/LoadingScreens/LoadScreenRagefireChasm.blp"
    fi

    echo "Packing ${stage_dir}"
    echo "Output  ${output_mpq}"
    "${mpq_tool}" pack "${stage_dir}" "${output_mpq}"
    verify_archive "${stage_dir}" "${output_mpq}"

    local file_count
    local checksum
    file_count="$(find "${stage_dir}" -type f | wc -l | tr -d ' ')"
    checksum="$(shasum -a 256 "${output_mpq}" | awk '{print $1}')"
    echo "Verified ${file_count} files in ${output_mpq}"
    echo "SHA256 ${checksum}"
}

publish_manifest() {
    local gameplay_mpq="${repo_root}/downloads/patch-X.MPQ"
    local locale_mpq="${repo_root}/downloads/patch-enUS-X.MPQ"
    local manifest_script="${repo_root}/site/scripts/generate-launcher-manifest.js"

    if [[ ! -f "${manifest_script}" ]]; then
        echo "Skipping website publish; ${manifest_script} does not exist."
        return
    fi

    mkdir -p "${site_download_dir}"
    cp "${gameplay_mpq}" "${site_download_dir}/patch-X.MPQ"
    cp "${locale_mpq}" "${site_download_dir}/patch-enUS-X.MPQ"

    node "${manifest_script}"
    echo "Published MPQs, manifest, and checksums to ${site_download_dir}"
}

if [[ $# -gt 0 ]]; then
    stage_dir="${1}"
    output_mpq="${2:-${repo_root}/downloads/patch-X.MPQ}"
    kind="gameplay"
    if [[ "${output_mpq}" == *"enUS"* || "${stage_dir}" == *"enus"* || "${stage_dir}" == *"enUS"* ]]; then
        kind="locale"
    fi

    pack_patch "${kind}" "${stage_dir}" "${output_mpq}"
    exit 0
fi

pack_patch "gameplay" "${repo_root}/downloads/patch-x-stage" "${repo_root}/downloads/patch-X.MPQ"
pack_patch "locale" "${repo_root}/downloads/patch-enus-x-stage" "${repo_root}/downloads/patch-enUS-X.MPQ"
publish_manifest
