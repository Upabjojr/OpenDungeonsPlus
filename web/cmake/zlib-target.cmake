# CEGUI links the ZLIB::ZLIB target that the exported configuration of OGRE mentions; the library
# itself comes with the final link.
if(NOT TARGET ZLIB::ZLIB)
  add_library(ZLIB::ZLIB INTERFACE IMPORTED GLOBAL)
endif()
