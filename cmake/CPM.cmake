set(_cpm_version 0.43.1)
set(_cpm_path "${CMAKE_BINARY_DIR}/cmake/CPM_${_cpm_version}.cmake")
set(_cpm_sha256 "1c40fc102ce9625d7de7eb14f541cab30cc3138dca627f0b0ec40293ce6c2934")

if(NOT EXISTS "${_cpm_path}")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/cmake")
    file(DOWNLOAD
        "https://github.com/cpm-cmake/CPM.cmake/releases/download/v${_cpm_version}/CPM.cmake"
        "${_cpm_path}"
        EXPECTED_HASH "SHA256=${_cpm_sha256}"
        STATUS _cpm_download_status
        TLS_VERIFY ON
    )
    list(GET _cpm_download_status 0 _cpm_download_code)
    if(NOT _cpm_download_code EQUAL 0)
        file(REMOVE "${_cpm_path}")
        message(FATAL_ERROR "CPM.cmake download failed: ${_cpm_download_status}")
    endif()
endif()

file(SHA256 "${_cpm_path}" _cpm_actual_sha256)
if(NOT _cpm_actual_sha256 STREQUAL _cpm_sha256)
    message(FATAL_ERROR "CPM.cmake SHA256 mismatch: expected ${_cpm_sha256}, got ${_cpm_actual_sha256}")
endif()

include("${_cpm_path}")
