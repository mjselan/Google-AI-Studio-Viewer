#!/usr/bin/env bash
# Source this file to load qt-local.env into QT_DIR.
#
# Precedence (this helper never overrides an already resolved value):
#   1. QT_DIR (explicit kit prefix)
#   2. QT_ROOT_DIR (CI)
#   3. QTDIR (Qt Creator / conventional environment variable)
#   4. QT_ROOT from qt-local.env, with QT_KIT appended when needed
#
# Usage:
#   . "$(dirname "$0")/qt-config.sh"
#   . "$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/qt-config.sh"

_QT_CONFIG_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ -z "${QT_DIR:-}" ] && [ -z "${QT_ROOT_DIR:-}" ] && [ -z "${QTDIR:-}" ] && [ -f "$_QT_CONFIG_DIR/qt-local.env" ]; then
    _QT_CONFIG_ROOT=""
    _QT_CONFIG_KIT=""

    while IFS= read -r _qt_line || [ -n "$_qt_line" ]; do
        _qt_line="${_qt_line%$'\r'}"
        if [[ "$_qt_line" =~ ^[[:space:]]*QT_ROOT[[:space:]]*=[[:space:]]*(.*)$ ]]; then
            _QT_CONFIG_ROOT="${BASH_REMATCH[1]}"
        elif [[ "$_qt_line" =~ ^[[:space:]]*QT_KIT[[:space:]]*=[[:space:]]*(.*)$ ]]; then
            _QT_CONFIG_KIT="${BASH_REMATCH[1]}"
        fi
    done < "$_QT_CONFIG_DIR/qt-local.env"

    # Strip surrounding whitespace and optional quotes.
    _QT_CONFIG_ROOT="${_QT_CONFIG_ROOT#"${_QT_CONFIG_ROOT%%[![:space:]]*}"}"
    _QT_CONFIG_ROOT="${_QT_CONFIG_ROOT%"${_QT_CONFIG_ROOT##*[![:space:]]}"}"
    _QT_CONFIG_ROOT="${_QT_CONFIG_ROOT#\"}"
    _QT_CONFIG_ROOT="${_QT_CONFIG_ROOT%\"}"
    _QT_CONFIG_KIT="${_QT_CONFIG_KIT#"${_QT_CONFIG_KIT%%[![:space:]]*}"}"
    _QT_CONFIG_KIT="${_QT_CONFIG_KIT%"${_QT_CONFIG_KIT##*[![:space:]]}"}"
    _QT_CONFIG_KIT="${_QT_CONFIG_KIT#\"}"
    _QT_CONFIG_KIT="${_QT_CONFIG_KIT%\"}"

    if [ -n "$_QT_CONFIG_ROOT" ]; then
        if [ -d "$_QT_CONFIG_ROOT/lib/cmake/Qt6" ] \
            || [ -x "$_QT_CONFIG_ROOT/bin/qmake" ] || [ -f "$_QT_CONFIG_ROOT/bin/qmake" ]; then
            QT_DIR="$_QT_CONFIG_ROOT"
        else
            if [ -n "$_QT_CONFIG_KIT" ]; then
                _QT_KIT="$_QT_CONFIG_KIT"
            elif [ -x "$_QT_CONFIG_ROOT/macos/bin/qmake" ] || [ -f "$_QT_CONFIG_ROOT/macos/bin/qmake" ]; then
                _QT_KIT="macos"
            elif [ -x "$_QT_CONFIG_ROOT/clang_64/bin/qmake" ] || [ -f "$_QT_CONFIG_ROOT/clang_64/bin/qmake" ]; then
                _QT_KIT="clang_64"
            elif [ -x "$_QT_CONFIG_ROOT/gcc_64/bin/qmake" ] || [ -f "$_QT_CONFIG_ROOT/gcc_64/bin/qmake" ]; then
                _QT_KIT="gcc_64"
            elif [ "$(uname -s)" = "Darwin" ]; then
                _QT_KIT="macos"
            else
                _QT_KIT="gcc_64"
            fi
            QT_DIR="$_QT_CONFIG_ROOT/$_QT_KIT"
        fi
        export QT_DIR
    fi
fi

unset _QT_CONFIG_DIR _QT_CONFIG_ROOT _QT_CONFIG_KIT _QT_KIT _qt_line
