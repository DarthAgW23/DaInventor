#ifndef STORAGE_H
#define STORAGE_H

#include "store.h"

//SAVE <file>
/* Write the store in the Appendix A format. Prints OK SAVE or ERR FILE_OPEN. */
//Saves the system data to the given file. Carts are not saved. 
void cmd_save(const Store *s, const char *filename);

//LOAD <file>
/* Replaces all data with the file's data and closes all carts. Prints OK LOAD or ERR FILE_OPEN. */
//Replaces the current data with the data in the file. On success, all carts are closed.
void cmd_load(Store *s, const char *filename);

#endif