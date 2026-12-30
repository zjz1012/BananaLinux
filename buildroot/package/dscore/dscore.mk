################################################################################
#
# dscore
#
################################################################################

# Prebuilt aarch64 DSCore (from kleinrein/rgds-core v0.9.4.3, GPL-3.0-or-later)
# with private Mesa 26.2.5 PanVK + Vulkan loader + libudev-zero + libzstd.
DSCORE_VERSION = 0.9.4.3
DSCORE_SOURCE = dscore-$(DSCORE_VERSION)-aarch64.tar.gz
DSCORE_SITE = https://github.com/zjz1012/dscore-banana/releases/download/v$(DSCORE_VERSION)
DSCORE_LICENSE = GPL-3.0-or-later (engine), MIT (PanVK/loader), ISC (libudev-zero)
DSCORE_LICENSE_FILES = LICENSE NOTICE.txt VULKAN-NOTICE.txt
DSCORE_DEPENDENCIES = sdl2

define DSCORE_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/rgds-experimental-vulkan $(TARGET_DIR)/usr/lib/dscore/rgds-experimental-vulkan
	$(INSTALL) -D -m 0644 $(@D)/LICENSE $(TARGET_DIR)/usr/lib/dscore/LICENSE
	$(INSTALL) -D -m 0644 $(@D)/NOTICE.txt $(TARGET_DIR)/usr/lib/dscore/NOTICE.txt
	$(INSTALL) -D -m 0644 $(@D)/VULKAN-NOTICE.txt $(TARGET_DIR)/usr/lib/dscore/VULKAN-NOTICE.txt
	$(INSTALL) -D -m 0755 $(@D)/lib/libvulkan.so.1 $(TARGET_DIR)/usr/lib/dscore/lib/libvulkan.so.1
	$(INSTALL) -D -m 0755 $(@D)/lib/libvulkan_panfrost.so $(TARGET_DIR)/usr/lib/dscore/lib/libvulkan_panfrost.so
	$(INSTALL) -D -m 0755 $(@D)/lib/libzstd.so.1 $(TARGET_DIR)/usr/lib/dscore/lib/libzstd.so.1
	$(INSTALL) -D -m 0755 $(@D)/lib/libudev.so.1 $(TARGET_DIR)/usr/lib/dscore/lib/libudev.so.1
	printf '{\n  "file_format_version": "1.0.0",\n  "ICD": {\n    "library_path": "/usr/lib/dscore/lib/libvulkan_panfrost.so",\n    "api_version": "1.3.0"\n  }\n}\n' \
		> $(TARGET_DIR)/usr/lib/dscore/panvk_icd.json
endef

$(eval $(generic-package))
