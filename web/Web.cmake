# Builds the game for browsers. Included by the main CMakeLists.txt when it is configured with
# emcmake; see web/README.md for the whole procedure.

set(OD_WEB_DEPS "" CACHE PATH "Folder where web/build-deps.sh built the dependencies")
if(NOT EXISTS "${OD_WEB_DEPS}/install/lib/libOgreMainStatic.a")
    message(FATAL_ERROR "Set OD_WEB_DEPS to the folder given to web/build-deps.sh")
endif()

set(OD_WEB_DIR ${CMAKE_SOURCE_DIR}/web)
set(OD_WEB_INSTALL ${OD_WEB_DEPS}/install)

# SFML events never come from a browser, and there is no stack to unwind for the crash log
list(REMOVE_ITEM OD_SOURCEFILES
    ${SRC}/modes/SFMLToOISListener.cpp
    ${SRC}/utils/StackTraceUnix.cpp)
list(APPEND OD_SOURCEFILES
    ${SRC}/utils/StackTraceStub.cpp
    ${OD_WEB_DIR}/src/Ois.cpp
    ${OD_WEB_DIR}/src/SfmlAudio.cpp
    ${OD_WEB_DIR}/src/SfmlSystemNetwork.cpp)

add_executable(${PROJECT_BINARY_NAME} ${OD_SOURCEFILES})

target_compile_definitions(${PROJECT_BINARY_NAME} PRIVATE CEGUI_STATIC)
target_compile_options(${PROJECT_BINARY_NAME} PRIVATE -fwasm-exceptions)

target_include_directories(${PROJECT_BINARY_NAME} PRIVATE ${SRC})
target_include_directories(${PROJECT_BINARY_NAME} SYSTEM PRIVATE
    ${OD_WEB_DIR}/include
    ${OD_WEB_DIR}/include/OIS
    ${OD_WEB_DEPS}/cegui/cegui/include
    ${OD_WEB_DEPS}/b-cegui/cegui/include
    ${OD_WEB_DEPS}/glm
    ${OD_WEB_INSTALL}/include
    ${OD_WEB_INSTALL}/include/OGRE
    ${OD_WEB_INSTALL}/include/OGRE/Bites
    ${OD_WEB_INSTALL}/include/OGRE/Overlay
    ${OD_WEB_INSTALL}/include/OGRE/RTShaderSystem)

set(OD_WEB_CEGUI_LIB ${OD_WEB_DEPS}/b-cegui/lib)
target_link_libraries(${PROJECT_BINARY_NAME}
    ${OD_WEB_CEGUI_LIB}/libCEGUIOgreRenderer-0_Static.a
    ${OD_WEB_CEGUI_LIB}/libCEGUICoreWindowRendererSet_Static.a
    ${OD_WEB_CEGUI_LIB}/libCEGUIExpatParser_Static.a
    ${OD_WEB_CEGUI_LIB}/libCEGUIBase-0_Static.a
    # Never used, as the images are read by OGRE, but CEGUI wants a default codec
    ${OD_WEB_CEGUI_LIB}/libCEGUITGAImageCodec_Static.a
    ${OD_WEB_INSTALL}/lib/libOgreBitesStatic.a
    ${OD_WEB_INSTALL}/lib/libOgreRTShaderSystemStatic.a
    ${OD_WEB_INSTALL}/lib/libOgreOverlayStatic.a
    ${OD_WEB_INSTALL}/lib/OGRE/libRenderSystem_GLES2Static.a
    ${OD_WEB_INSTALL}/lib/libOgreGLSupportStatic.a
    ${OD_WEB_INSTALL}/lib/OGRE/libPlugin_OctreeSceneManagerStatic.a
    ${OD_WEB_INSTALL}/lib/OGRE/libPlugin_ParticleFXStatic.a
    ${OD_WEB_INSTALL}/lib/OGRE/libCodec_STBIStatic.a
    ${OD_WEB_INSTALL}/lib/libOgreMainStatic.a
    ${OD_WEB_INSTALL}/lib/libexpat.a
    ${OD_WEB_INSTALL}/lib/libboost_filesystem.a
    ${OD_WEB_INSTALL}/lib/libboost_program_options.a
    ${OD_WEB_INSTALL}/lib/libboost_system.a)

target_link_options(${PROJECT_BINARY_NAME} PRIVATE
    -fwasm-exceptions
    --use-port=freetype
    --use-port=zlib
    "SHELL:--js-library ${OD_WEB_DIR}/src/library_audio.js"
    -lidbfs.js
    -lEGL
    -sMIN_WEBGL_VERSION=2
    -sMAX_WEBGL_VERSION=2
    -sFULL_ES3=1
    -sALLOW_MEMORY_GROWTH=1
    -sINITIAL_MEMORY=256MB
    -sMAXIMUM_MEMORY=4GB
    -sSTACK_SIZE=5MB
    -sEXIT_RUNTIME=0
    -sFORCE_FILESYSTEM=1
    # What web/shell.html uses
    -sEXPORTED_RUNTIME_METHODS=FS,IDBFS,addRunDependency,removeRunDependency)

set_target_properties(${PROJECT_BINARY_NAME} PROPERTIES
    SUFFIX ".js"
    LINK_DEPENDS "${OD_WEB_DIR}/src/library_audio.js")
