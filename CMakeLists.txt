cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# The one firmware version: web UI, API, Home Assistant and node updates all show
# it. A release tag must match ("v" + this), see .github/workflows/release.yml.
set(PROJECT_VER "1.1.0")
project(planthub)
