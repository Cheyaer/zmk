# add sensor driver source into the app target so DEVICE_DT_INST_DEFINE objects get linked
target_sources(app PRIVATE mx8650.c)
