# NIC-Strelka — sysbuild: NIC-SDK's module for MCUboot's build, the VBUS gate (NIC-SDK's NRF.md).
if(NOT NIC_SDK)
  set(NIC_SDK ${CMAKE_CURRENT_LIST_DIR}/../../../NIC-SDK)
endif()
set(mcuboot_EXTRA_ZEPHYR_MODULES ${NIC_SDK}/nrf/vbusgate CACHE INTERNAL "")
