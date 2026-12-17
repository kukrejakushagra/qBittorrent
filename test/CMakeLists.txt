find_package(Qt6 REQUIRED COMPONENTS Test)

enable_testing(true)
add_custom_target(check COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure)

include_directories("../src")

set(testFiles
    testalgorithm.cpp
    testbittorrentpeeraddress.cpp
    testbittorrenttorrentdescriptor.cpp
    testbittorrenttrackerentry.cpp
    testconceptsexplicitlyconvertibleto.cpp
    testconceptsstringable.cpp
    testglobal.cpp
    testhttprequestparser.cpp
    testorderedset.cpp
    testpath.cpp
    testrssautodownloadrule.cpp
    testutilsbytearray.cpp
    testutilscompare.cpp
    testutilsdatetime.cpp
    testutilsdict.cpp
    testutilsfs.cpp
    testutilsgzip.cpp
    testutilshashvalue.cpp
    testutilsio.cpp
    testutilsmisc.cpp
    testutilsnet.cpp
    testutilsnumber.cpp
    testutilsstring.cpp
    testutilsversion.cpp
)

set(webUITestFiles
    testwebuirequestorigin.cpp
    testwebuitranslationutils.cpp
)

if (WEBUI)
    list(APPEND testFiles ${webUITestFiles})
endif()

# sTorrent minimal interface: logic
set(minimalUITestFiles
    testminimalutils.cpp
    testspeedhistory.cpp
)
list(APPEND testFiles ${minimalUITestFiles})

foreach(testFile ${testFiles})
    get_filename_component(testFilename "${testFile}" NAME_WLE)

    add_executable("${testFilename}" "${testFile}")
    target_link_libraries("${testFilename}" PRIVATE Qt::Test qbt_base)
    if (testFile IN_LIST webUITestFiles)
        target_link_libraries("${testFilename}" PRIVATE qbt_webui)
    endif()

    if (testFile STREQUAL "testminimalutils.cpp")
        # pure code of the GUI library, compiled into the test so it needs no GUI
        target_sources("${testFilename}" PRIVATE "${CMAKE_SOURCE_DIR}/src/gui/minimal/minimalutils.cpp")
    elseif (testFile STREQUAL "testspeedhistory.cpp")
        target_sources("${testFilename}" PRIVATE "${CMAKE_SOURCE_DIR}/src/gui/minimal/speedtimeline.cpp")
    endif()

    add_test(NAME "${testFilename}" COMMAND "${testFilename}")

    add_dependencies(check "${testFilename}")
endforeach()
