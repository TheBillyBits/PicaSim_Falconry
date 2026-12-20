# vcpkg triplet for PicaSim Falconry on Windows: the standard x64-windows (dynamic libraries, dynamic CRT), plus
# /PDBALTPATH so the DLLs that vcpkg builds (openxr_loader.dll, jsoncpp.dll) record only their .pdb's file name, not
# the full path of the build folder on the machine that built them. Used through VCPKG_OVERLAY_TRIPLETS (see
# CMakePresets.json).
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE dynamic)
set(VCPKG_LINKER_FLAGS "/PDBALTPATH:%_PDB%")
