project (simulator)

add_subdirectory (physics)
add_subdirectory (device)
add_subdirectory (solver)
add_subdirectory (rkf5)
add_subdirectory (rk4)
add_subdirectory (euler2)
add_subdirectory (euler)
add_subdirectory (vehicle)
add_subdirectory (train)
add_subdirectory (topology)
add_subdirectory (scenario-manager)
add_subdirectory (model)
add_subdirectory (simulator)

add_subdirectory (krm395)
add_subdirectory (krm130)
add_subdirectory (vr242)
add_subdirectory (vr292)
add_subdirectory (vr483)
add_subdirectory (ar265)
add_subdirectory (kvt224)
add_subdirectory (kvt254)
add_subdirectory (epk150)
add_subdirectory (evr305)
add_subdirectory (sa3)
add_subdirectory (hose369a)
add_subdirectory (joint-coupling)
add_subdirectory (joint-coupling-sa3)
add_subdirectory (joint-pneumo-hose)
add_subdirectory (joint-pneumo-hose-epb)

add_subdirectory (connector-speedmap)
add_subdirectory (trajectory-speedmap)
add_subdirectory (connector-ALSN)
add_subdirectory (trajectory-ALSN)

# Общие заголовки ставятся в SDK целиком: установленные заголовки библиотек
# включают их по имени (например vehicle-control-signals-container.h включает
# control-priority.h), а внешние потребители SDK (аддоны) иначе не собираются.
install(DIRECTORY ../common-headers/
    DESTINATION sdk/include
    FILES_MATCHING PATTERN "*.h")
