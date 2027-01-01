include(CMakeFindDependencyMacro)
find_dependency(Qt6 COMPONENTS Core)
find_dependency(Journal)
include(${CMAKE_CURRENT_LIST_DIR}/RouteReaderTargets.cmake)
