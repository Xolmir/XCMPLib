#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run explicitly after creating the repository and pushing main and v0.1.0.
set -euo pipefail
repo=Xolmir/XCMPLib
cd "$(dirname "$0")/.."
head=$(git rev-parse 'v0.1.0^{commit}')
for ref in main v0.1.0; do
  [[ "$(gh api "repos/$repo/commits/$ref" --jq .sha)" == "$head" ]] || {
    echo "Check remote $ref before changing repository settings" >&2
    exit 1
  }
done
gh repo edit "$repo" --description "Experimental lossless image compression with R16 and A16, SIMD and parallel coding in C and C++." \
  --add-topic compression,lossless-compression,image-compression,image-codec,compression-algorithm,entropy-coding,rans,simd,avx2,neon,webassembly,cpp,c,image-processing,experimental
if ! gh release view v0.1.0 --repo "$repo" >/dev/null 2>&1; then
  gh release create v0.1.0 --repo "$repo" --verify-tag --draft --prerelease \
    --title "XCMPLib v0.1.0 · Experimental" --notes-file .github/release.md
fi
