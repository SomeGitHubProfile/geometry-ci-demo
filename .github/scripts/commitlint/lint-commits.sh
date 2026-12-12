#!/usr/bin/env bash

set -euo pipefail

REPO_ROOT="${GITHUB_WORKSPACE:-$(git rev-parse --show-toplevel)}"

EVENT_NAME="${EVENT_NAME:?EVENT_NAME is required}"
DEFAULT_BRANCH="${DEFAULT_BRANCH:?DEFAULT_BRANCH is required}"

cd "$REPO_ROOT"

case "$EVENT_NAME" in
    pull_request)
        from="${PR_BASE_SHA:-}"
        to="${PR_HEAD_SHA:-}"
        ;;

    push)
        from="${PUSH_BEFORE_SHA:-}"
        to="${PUSH_AFTER_SHA:-}"

        if [[ "$from" =~ ^0+$ ]]; then
            git fetch origin "refs/heads/$DEFAULT_BRANCH:refs/remotes/origin/$DEFAULT_BRANCH" || true
            from="$(git merge-base "origin/$DEFAULT_BRANCH" "$to" || true)"
        fi
        ;;

    *)
        echo "Unsupported event: $EVENT_NAME" >&2
        exit 1
        ;;
esac

cli="$REPO_ROOT/tools/commitlint/node_modules/@commitlint/cli/cli.js"

args=(
    --config "$REPO_ROOT/commitlint.config.js"
    --cwd "$REPO_ROOT"
)

if [[ -n "$from" && -n "$to" && "$from" != "$to" ]]; then
    args+=(--from "$from" --to "$to")
else
    args+=(--last)
fi

node "$cli" "${args[@]}"
