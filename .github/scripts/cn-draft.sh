#!/usr/bin/env bash
set -euo pipefail
[[ $RUN_ID =~ ^[0-9]+$ && $TAG =~ ^v([0-9]+(\.[0-9]+)+)-bananaosCN$ ]]
version=${BASH_REMATCH[1]}
notes="$PWD/docs/releases/$version-cn.md"
[[ -s $notes && -n $TITLE ]]
api="repos/$GH_REPO"
run="$api/actions/runs/$RUN_ID"
work=$(mktemp -d)
cd "$work"
gh api "$run" >run.json
jq -e '.head_branch=="china-edition" and .event=="workflow_dispatch" and .path==".github/workflows/ci.yml" and .status=="completed"' run.json
sha=$(jq -r .head_sha run.json)
[[ $(gh api "$api/contents/VERSION?ref=$sha" -q .content | base64 -d) == "$version" ]]
# Only this already tested build had a known QEMU timeout. Never publish automatically.
if [[ $RUN_ID == 53109214453 && $sha == f5fffe01c73987e6f97cbc051561d7e72d9c2fe6 ]]; then
    echo "::warning::Known boot test timeout on CI 289. Manual hardware sign-off required."
else
    jq -e '.conclusion=="success"' run.json
fi
gh api "$run/jobs" >jobs.json
for job in checks 'image (rgds)' 'image (rgds-plus)'; do
    jq -e --arg job "$job" 'any(.jobs[]; .name==$job and .conclusion=="success")' jobs.json
done
gh api "$api/git/matching-refs/tags/$TAG" | jq -e --arg tag "refs/tags/$TAG" 'all(.[]; .ref!=$tag)'
# The Actions token may not create a release for an older commit.
# Allow an owner-prepared empty draft only if its source and title match.
find_draft() {
    gh api --paginate "$api/releases?per_page=100" --slurp >pages.json
    jq -e --arg tag "$TAG" --arg sha "$sha" --arg title "$TITLE" '
      [.[][] | select(.tag_name==$tag)] |
      if length==0 then "new"
      elif length==1 and (.[0] | .draft and (.prerelease|not) and .target_commitish==$sha and .name==$title and (.assets|length)==0)
      then "empty"
      else error("Existing release is not an empty matching draft") end' -r pages.json
}
mode=$(find_draft)
gh api "$run/artifacts?per_page=100" >artifacts.json
mkdir out
for board in rgds rgds-plus; do
    base=banana-$board
    pkg=$base-$version.update
    img=$base.img.gz
    sums=SHA256SUMS-$board.txt
    jq -e --arg name "$base" '[.artifacts[]|select(.name==$name and .expired==false)] | select(length==1) | .[0]' artifacts.json >meta
    gh api "$api/actions/artifacts/$(jq -r .id meta)/zip" >artifact.zip
    [[ "sha256:$(sha256sum artifact.zip | cut -d' ' -f1)" == "$(jq -r .digest meta)" ]]
    unzip -j artifact.zip "$img" "$pkg.tar" -d out
    gzip -t "out/$img"
    mkdir "$board"
    tar -xf "out/$pkg.tar" -C "$board" --no-same-owner
    (
        cd "$board/$pkg"
        [[ $(cat VERSION) == "$version" && $(cat board) == "$board" ]]
        dtb=rk3568-anbernic-rg-ds
        if [[ $board == rgds-plus ]]; then dtb+=-plus; fi
        [[ -s Image && -s rootfs.squashfs && -s $dtb.dtb ]]
        sha256sum -c sha256sums
    )
    (cd out && sha256sum "$pkg.tar" "$img" >"$sums" && sha256sum -c "$sums")
done
if [[ $mode == empty ]]; then
    [[ $(find_draft) == empty ]]
    gh release upload "$TAG" out/*
else
    gh release create "$TAG" out/* --draft --target "$sha" --title "$TITLE" --notes-file "$notes"
fi
gh api "$api/releases?per_page=100" | jq -e --arg tag "$TAG" --arg sha "$sha" '.[]|select(.tag_name==$tag and .draft and (.prerelease|not) and .target_commitish==$sha and (.assets|length)==6)' >draft.json
for path in out/*; do
    jq -e --arg name "${path##*/}" --arg hash "sha256:$(sha256sum "$path" | cut -d' ' -f1)" 'any(.assets[]; .name==$name and .state=="uploaded" and .digest==$hash)' draft.json
done
echo "Verified draft $(jq -r .html_url draft.json) for $sha" >> "$GITHUB_STEP_SUMMARY"
