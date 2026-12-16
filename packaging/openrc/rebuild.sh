#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
set -eu
exec /usr/bin/python3 -I /usr/local/src/gbx570fan/manage.py rebuild "$@"
