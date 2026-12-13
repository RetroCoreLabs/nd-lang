/*
 * ND-500 Archive (ar) Format Header
 * 
 * Based on BSD 4.3 ar format used by NDIX-C
 * This defines the archive file format for ND-500/ND-5000 object libraries
 */

#ifndef _ND500_AR_H
#define _ND500_AR_H

/* Archive magic string - standard BSD format */
#define ARMAG   "!<arch>\n"     /* String that begins an archive file */
#define SARMAG  8               /* Size of that string */

#define ARFMAG  "`\n"           /* String in ar_fmag at end of each header */

/* Archive member header - appears before each member in the archive */
struct ar_hdr {
    char ar_name[16];       /* Member file name, sometimes / terminated */
    char ar_date[12];       /* File date, decimal seconds since Epoch */
    char ar_uid[6];         /* User ID, in ASCII decimal */
    char ar_gid[6];         /* Group ID, in ASCII decimal */
    char ar_mode[8];        /* File mode, in ASCII octal */
    char ar_size[10];       /* File size, in ASCII decimal */
    char ar_fmag[2];        /* Always contains ARFMAG */
};

#endif /* _ND500_AR_H */

