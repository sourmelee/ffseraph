/* Where the program's __thread variables start, how much of them has initial
   values, and their whole size. See prepareThreadStorage in gthr_ps3.cpp. */
seraphThreadStorage = ADDR(.tdata);
seraphThreadStorageFilled = SIZEOF(.tdata);
seraphThreadStorageSize = ADDR(.tbss) + SIZEOF(.tbss) - ADDR(.tdata);
