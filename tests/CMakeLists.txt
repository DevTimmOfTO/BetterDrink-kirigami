find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test)

# Every suite links only betterdrink_core (src/core): plain Qt Core, no
# QGuiApplication, QML engine or KConfig. That's the point of keeping the
# app's logic there. Each file mirrors one or more of the Flutter
# reference's test/*_test.dart files case-for-case.
function(betterdrink_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE betterdrink_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

betterdrink_add_test(hydrationmath_test)
betterdrink_add_test(calculators_test)
betterdrink_add_test(history_test)
betterdrink_add_test(streak_test)
