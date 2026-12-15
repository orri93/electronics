# Runs on every build (cmake -P) so the git revision and build time are never stale.
# Required: VERSION_FILE, TEMPLATE, OUTPUT, GIT_DIR.
file(STRINGS "${VERSION_FILE}" FIRMWARE_VERSION LIMIT_COUNT 1)
string(STRIP "${FIRMWARE_VERSION}" FIRMWARE_VERSION)

set(FIRMWARE_GIT_REVISION "unknown")
find_program(GIT_EXECUTABLE git)
if(GIT_EXECUTABLE)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --short=8 HEAD
                    WORKING_DIRECTORY "${GIT_DIR}"
                    OUTPUT_VARIABLE revision RESULT_VARIABLE revision_result
                    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(revision_result EQUAL 0 AND revision)
        set(FIRMWARE_GIT_REVISION "${revision}")
        # Tracked changes under the project directory mark the build as dirty.
        execute_process(COMMAND "${GIT_EXECUTABLE}" status --porcelain --untracked-files=no -- .
                        WORKING_DIRECTORY "${GIT_DIR}"
                        OUTPUT_VARIABLE changes OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(changes)
            set(FIRMWARE_GIT_REVISION "${FIRMWARE_GIT_REVISION}-dirty")
        endif()
    endif()
endif()

string(TIMESTAMP FIRMWARE_BUILD_TIME "%Y-%m-%d %H:%M:%S UTC" UTC)

# configure_file leaves the output untouched when its content is unchanged.
configure_file("${TEMPLATE}" "${OUTPUT}" @ONLY)
