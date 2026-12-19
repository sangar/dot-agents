#include "net/internal/pool.h"

int app_run(Store *store) { return store_close(store) == ERR_OK; }
