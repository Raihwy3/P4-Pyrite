target_sources(p4port PRIVATE
  src/platform/files/vfs.c
  src/platform/files/iso9660.c
  src/platform/files/io_worker.c
  src/platform/files/sce_file.c
  src/platform/files/sce_cdvd.c
  src/platform/files/sce_adxf.c
  src/platform/files/adxf_partition.c
  src/platform/files/adxf_fsvr.c
  src/platform/files/rofs_host.c
)
