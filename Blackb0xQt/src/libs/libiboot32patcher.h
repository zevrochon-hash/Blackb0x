//
//  libiboot32patcher.h
//  Blackb0x
//
//  Created by spiral on 12/10/20.
//  Copyright © 2020 spiral. All rights reserved.
//

#ifdef __cplusplus
extern "C" {
#endif

#ifndef libiboot32patcher_h
#define libiboot32patcher_h


int iBootPatcher(char *infile, char *outfile, const char *args, const char *RSA, const char *debug, const char *ticket, const char *kaslr);

#endif /* libiboot32patcher_h */

#ifdef __cplusplus
}
#endif
