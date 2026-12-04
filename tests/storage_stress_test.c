/* Reuse the complete NOR/board mock; execute the actual 92% workload. */
#include "storage_test.c"
#include "app/storage_stress.h"
#include "app/app_storage_internal.h"
uint32_t storage_stress_tests_run(void);

static int run_to_end(void)
{
    for (unsigned step=0U; storage_stress_active() && step<100000U; ++step)
    {
        storage_stress_update();
        *(volatile uint32_t *)0x40000004UL=storage_stress_status()->stage;
        *(volatile uint32_t *)0x40000008UL=storage_stress_status()->offset;
        *(volatile uint32_t *)0x4000000CUL=storage_stress_status()->round;
    }
    return storage_stress_active() ? -999 : storage_stress_status()->error;
}
uint32_t storage_stress_tests_run(void)
{
    background_service_set(storage_background_probe);
    app_storage_init(); CHECK(!app_storage_status()->mounted);
    CHECK(app_storage_format()==0); CHECK(app_storage_write_test()==0);
    unsigned erases=s_erases, programs=s_programs;
    CHECK(app_storage_command('S',0U)); CHECK(app_storage_command('!',10001U));
    CHECK(!storage_stress_active() && s_erases==erases && s_programs==programs);
    CHECK(app_storage_command('S',11000U)); CHECK(app_storage_command('!',11001U));
    CHECK(storage_stress_active());
    CHECK(app_storage_format()==LFS_ERR_BADF);
    CHECK(app_storage_unmount()==LFS_ERR_BADF);
    erases=s_erases; programs=s_programs;
    CHECK(app_storage_command('F',11002U) && app_storage_command('!',11003U));
    CHECK(s_erases==erases && s_programs==programs); /* commands isolated */
    CHECK(run_to_end()==0 && storage_stress_status()->stage==STORAGE_STRESS_PASS);
    const storage_stress_status_t * state=storage_stress_status();
    CHECK(state->round==2U && state->mismatches==0U && state->checked_bytes==3U*state->target);
    CHECK(state->target*100U/W25Q64_CAPACITY>=90U);
    lfs_flash_audit_t audit=lfs_flash_bd_audit();
    CHECK(audit.programmed_blocks*100U>=2048U*90U && audit.erased_blocks*100U>=2048U*90U);
    for (uint32_t i=POCKET_FS_SIZE;i<W25Q64_CAPACITY;++i) { CHECK(NOR[i]==0x69U); }
    CHECK(app_storage_read_test()==0); /* original marker is preserved */
    CHECK(app_storage_unmount()==0); s_sr1=0x9CU;
    erases=s_erases; programs=s_programs; unsigned status_writes=s_status_writes;
    app_storage_init(); CHECK(app_storage_status()->verified);
    CHECK(storage_stress_start(true)==0 && run_to_end()==0);
    CHECK(storage_stress_status()->checked_bytes==state->target);
    CHECK(s_erases==erases && s_programs==programs && s_status_writes==status_writes && s_sr1==0x9CU);
    /* Inject a physical NOR bit error, then discard all filesystem caches. */
    lfs_t * fs=app_storage_acquire(); CHECK(fs!=NULL);
    CHECK(lfs_file_opencfg(fs,&s_extra_file,"/pocket-stress.bin",LFS_O_RDONLY,&s_extra_config)==0);
    uint8_t value;
    CHECK(lfs_file_seek(fs,&s_extra_file,128,LFS_SEEK_SET)==128);
    CHECK(lfs_file_read(fs,&s_extra_file,&value,1U)==1);
    uint32_t physical=s_extra_file.block*4096U+s_extra_file.off-1U;
    CHECK(lfs_file_close(fs,&s_extra_file)==0); app_storage_release(0,false);
    NOR[physical]^=0xFFU;
    CHECK(app_storage_unmount()==0 && app_storage_mount()==0);
    CHECK(storage_stress_start(true)==0 && run_to_end()==LFS_ERR_CORRUPT);
    CHECK(storage_stress_status()->offset==128U && storage_stress_status()->mismatches==1U);
    CHECK(app_storage_command('k',12000U)); CHECK(app_storage_command('!',12001U));
    CHECK(app_storage_read_test()==0);
    CHECK(storage_stress_start(true)==LFS_ERR_NOENT); /* deletion scoped to test file */
    CHECK(storage_stress_start(false)==0); storage_stress_update();
    CHECK(app_storage_command('x',13000U) && !storage_stress_active());
    CHECK(storage_stress_status()->stage==STORAGE_STRESS_CANCELLED);
    CHECK(storage_stress_cleanup()==0);
    /* Existing user files must cause a space refusal, never auto-format. */
    fs=app_storage_acquire(); CHECK(fs!=NULL);
    CHECK(lfs_file_opencfg(fs,&s_extra_file,"/user.bin",LFS_O_WRONLY|LFS_O_CREAT,&s_extra_config)==0);
    uint8_t buffer[512]; memset(buffer,0x39,sizeof(buffer));
    for(unsigned i=0U;i<750U;++i) { CHECK(lfs_file_write(fs,&s_extra_file,buffer,sizeof(buffer))==512); }
    CHECK(lfs_file_close(fs,&s_extra_file)==0); app_storage_release(0,false);
    erases=s_erases; programs=s_programs;
    CHECK(storage_stress_start(false)==LFS_ERR_NOSPC && !storage_stress_active());
    CHECK(s_erases==erases && s_programs==programs);
    CHECK(app_storage_read_test()==0);
    CHECK(s_background_polls>100U);
    background_service_set(NULL);
    return 0U;
}
