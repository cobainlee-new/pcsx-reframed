/* Changed for pcsx-reframed by Cobain Lee, 2026-12-27: ROM hacks that need an older emulator's CPU are found by their code (CHANGES.md) */
#ifndef DATABASE_H
#define DATABASE_H

void Apply_Hacks_Cdrom(const unsigned char *exe_msf);
int check_unsatisfied_libcrypt(void);
void libcrypt_from_drive(void);

#endif
