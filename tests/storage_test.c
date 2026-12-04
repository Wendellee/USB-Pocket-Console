/* Real littlefs + application + block adapter + W25Q64 + board port.
 * Only the physical QSPI device and LCD/RTT endpoints are replaced. */
#include "app/app_storage.h"
#include "components/storage/lfs_flash_bd.h"
#include "app/demos/flash_demo.h"
#include "app/demos/flash_write_demo.h"
#include "hal_data.h"
#include "ui/widgets/ui_label.h"
#include "ui/gfx/fonts/ui_fonts.h"
#include "board/service/background.h"
#include <string.h>
#define CHECK(x) do { if (!(x)) { return __LINE__; } } while (0)
#define NOR ((uint8_t *)0x30000000UL)
qspi_instance_ctrl_t g_qspi_flash_ctrl;
const spi_flash_cfg_t g_qspi_flash_cfg = {0};
static uint8_t s_sr1 = 0x9CU, s_sr2 = 2U, s_sr3, s_command;
static uint32_t s_address, s_erases, s_programs, s_status_writes, s_busy;
static bool s_pending, s_volatile, s_stuck, s_ignore_program, s_ignore_erase;
static int s_key = -1;
static unsigned s_forbidden;
static flash_write_result_t s_legacy;
static lfs_t s_extra_lfs;
static lfs_file_t s_extra_file;
static uint8_t s_extra_cache[256];
static const struct lfs_file_config s_extra_config = {.buffer=s_extra_cache};
static char s_lcd_result[14];
static unsigned s_background_polls;
static void storage_background_probe(void) { ++s_background_polls; }
uint32_t storage_tests_run(void);
fsp_err_t R_QSPI_Open(spi_flash_ctrl_t * p, spi_flash_cfg_t const * const c)
{ (void)p; (void)c; R_QSPI->SFMPMD=0U; return FSP_SUCCESS; }
fsp_err_t R_QSPI_Close(spi_flash_ctrl_t * p) { (void)p; s_pending=false; return FSP_SUCCESS; }
void R_BSP_SoftwareDelay(uint32_t delay, bsp_delay_units_t units) { (void)delay; (void)units; }
void debug_port_printf(const char * format, ...) { (void)format; }
int debug_port_get_key(void) { int k=s_key; s_key=-1; return k; }
bool app_hid_command(int key);
bool app_hid_command(int key) { (void)key; return false; }
bool flash_write_active(void) { return false; }
const flash_write_result_t * flash_write_result(void) { return &s_legacy; }
const char * flash_write_stage_name(void) { return "Not run"; }
void flash_write_start(uint32_t now) { (void)now; ++s_forbidden; }
void flash_write_start_nonvolatile(uint32_t now) { (void)now; ++s_forbidden; }
fsp_err_t ui_label_draw(const ui_font_t * font, const char * text, int16_t x, int16_t y, uint16_t w, uint16_t fg, uint16_t bg)
{
    (void)font; (void)x; (void)w; (void)fg; (void)bg;
    if (y==75) { memcpy(s_lcd_result,text,sizeof(s_lcd_result)); }
    return FSP_SUCCESS;
}
const ui_font_t * ui_font_11(void) { return NULL; }
__attribute__((noreturn)) void __assert_func(const char * file, int line, const char * func, const char * expr)
{ (void)file; (void)line; (void)func; (void)expr; for (;;) { __asm volatile("bkpt #0"); } }

fsp_err_t R_QSPI_DirectWrite(spi_flash_ctrl_t * p, uint8_t const * const tx, uint32_t n, bool keep)
{
    (void)p;
    if (s_pending || !n) { return FSP_ERR_INVALID_CALL; }
    s_command=tx[0];
    if (keep)
    {
        if (s_command==3U && n==4U) { s_address=((uint32_t)tx[1]<<16)|((uint32_t)tx[2]<<8)|tx[3]; }
        else if (n!=1U) { return FSP_ERR_INVALID_ARGUMENT; }
        s_pending=true; return FSP_SUCCESS;
    }
    if (s_command==0x50U && n==1U) { s_volatile=true; return FSP_SUCCESS; }
    if (s_command==1U && n==2U && s_volatile)
    {
        if (R_QSPI->SFMPMD & R_QSPI_SFMPMD_SFMWPL_Msk) { s_sr1=tx[1]; ++s_status_writes; }
        s_volatile=false; return FSP_SUCCESS;
    }
    if (s_command==6U && n==1U) { s_sr1|=2U; return FSP_SUCCESS; }
    if (s_command==4U && n==1U) { s_sr1&=(uint8_t)~2U; return FSP_SUCCESS; }
    if ((s_sr1 & 0x1FU)!=2U) { return FSP_ERR_WRITE_FAILED; }
    uint32_t address=n>=4U ? ((uint32_t)tx[1]<<16)|((uint32_t)tx[2]<<8)|tx[3] : 0U;
    if (s_command==0x20U && n==4U && address%4096U==0U && address<=W25Q64_CAPACITY-4096U)
    { if (!s_ignore_erase) { memset(NOR+address,0xFF,4096U); } ++s_erases; }
    else if (s_command==2U && n>4U && n<=260U && address%256U+n-4U<=256U && address+n-4U<=W25Q64_CAPACITY)
    { if (!s_ignore_program) { for (uint32_t i=4U;i<n;++i) { NOR[address+i-4U]&=tx[i]; } } ++s_programs; }
    else { return FSP_ERR_INVALID_ARGUMENT; }
    s_sr1=(uint8_t)((s_sr1 & (uint8_t)~2U)|1U); s_busy=2U;
    return FSP_SUCCESS;
}

fsp_err_t R_QSPI_DirectRead(spi_flash_ctrl_t * p, uint8_t * const data, uint32_t n)
{
    (void)p;
    if (!s_pending) { return FSP_ERR_INVALID_CALL; } s_pending=false;
    if (s_command==0x9FU && n==3U) { data[0]=0xEFU;data[1]=0x40U;data[2]=0x17U; }
    else if (s_command==5U && n==1U)
    { if (s_busy && !s_stuck && --s_busy==0U) { s_sr1&=(uint8_t)~1U; } data[0]=s_sr1; }
    else if (s_command==0x35U && n==1U) { data[0]=s_sr2; }
    else if (s_command==0x15U && n==1U) { data[0]=s_sr3; }
    else if (s_command==3U && !(s_sr1&1U) && s_address<W25Q64_CAPACITY && n<=W25Q64_CAPACITY-s_address)
    { memcpy(data,NOR+s_address,n); }
    else { return FSP_ERR_INVALID_ARGUMENT; }
    return FSP_SUCCESS;
}

uint32_t storage_tests_run(void)
{
    const struct lfs_config * c=lfs_flash_bd_config();
    background_service_set(storage_background_probe);
    uint8_t data[512]; memset(data,0xA5,sizeof(data));
    /* A fresh boot and mount failure must never change flash contents/protection. */
    app_storage_init();
    CHECK(!app_storage_status()->mounted && s_erases==0U && s_programs==0U && s_status_writes==0U);
    CHECK(app_storage_draw()==FSP_SUCCESS && strcmp(s_lcd_result,"Result: -0084")==0);
    CHECK((R_QSPI->SFMPMD & R_QSPI_SFMPMD_SFMWPL_Msk)!=0U);
    CHECK(app_storage_write_test()<0 && s_programs==0U);
    CHECK(w25q64_sector_erase_begin(1U)==FSP_ERR_INVALID_ARGUMENT);
    CHECK(w25q64_sector_erase_begin(W25Q64_CAPACITY)==FSP_ERR_INVALID_ARGUMENT);
    CHECK(c->erase(c,c->block_count)==LFS_ERR_INVAL);
    CHECK(c->prog(c,0U,1U,data,16U)==LFS_ERR_INVAL);
    CHECK(c->read(c,c->block_count,0U,data,16U)==LFS_ERR_INVAL);
    CHECK(c->prog(c,0U,0U,data,16U)==LFS_ERR_IO); /* no implicit unlock */
    CHECK(app_storage_command('!',0U) && s_erases==0U);
    CHECK(app_storage_command('F',0U)); CHECK(app_storage_command('!',10001U) && s_erases==0U);
    CHECK(app_storage_command('F',10002U)); CHECK(app_storage_command('s',10003U));
    CHECK(app_storage_command('!',10004U) && s_erases==0U);
    s_key='E'; flash_demo_poll(10005U); s_key='N'; flash_demo_poll(10006U);
    CHECK(s_forbidden==0U && s_erases==0U);
    CHECK(app_storage_command('F',11000U)); CHECK(app_storage_command('!',11001U));
    CHECK(app_storage_status()->mounted && s_erases>0U && s_sr2==2U && (s_sr1&0x1CU)==0U);
    CHECK(app_storage_read_test()==LFS_ERR_NOENT);
    CHECK(app_storage_write_test()==0 && app_storage_status()->verified);
    CHECK(app_storage_draw()==FSP_SUCCESS && strcmp(s_lcd_result,"Result: +0000")==0);
    CHECK(app_storage_unmount()==0);
    /* Recreate mount context and restore power-on protection, preserving the array. */
    s_sr1=0x9CU; unsigned e=s_erases,p=s_programs,w=s_status_writes;
    app_storage_init();
    CHECK(app_storage_status()->mounted && app_storage_status()->verified);
    CHECK(s_erases==e && s_programs==p && s_status_writes==w && s_sr1==0x9CU);
    CHECK(app_storage_read_test()==0);
    CHECK(app_storage_unmount()==0);
    /* Exercise non-inline, multi-block files through littlefs, not just raw I/O. */
    CHECK(lfs_flash_bd_prepare_write()==FSP_SUCCESS);
    CHECK(lfs_mount(&s_extra_lfs,c)==0);
    CHECK(lfs_file_opencfg(&s_extra_lfs,&s_extra_file,"/large.bin",LFS_O_WRONLY|LFS_O_CREAT,&s_extra_config)==0);
    for (unsigned chunk=0U;chunk<18U;++chunk)
    {
        memset(data,(int)chunk,sizeof(data));
        CHECK(lfs_file_write(&s_extra_lfs,&s_extra_file,data,sizeof(data))==(lfs_ssize_t)sizeof(data));
    }
    CHECK(lfs_file_close(&s_extra_lfs,&s_extra_file)==0);
    CHECK(lfs_unmount(&s_extra_lfs)==0);
    memset(&s_extra_lfs,0,sizeof(s_extra_lfs));
    CHECK(lfs_mount(&s_extra_lfs,c)==0);
    CHECK(lfs_file_opencfg(&s_extra_lfs,&s_extra_file,"/large.bin",LFS_O_RDONLY,&s_extra_config)==0);
    CHECK(lfs_file_size(&s_extra_lfs,&s_extra_file)==18*512);
    for (unsigned chunk=0U;chunk<18U;++chunk)
    {
        CHECK(lfs_file_read(&s_extra_lfs,&s_extra_file,data,sizeof(data))==(lfs_ssize_t)sizeof(data));
        for (unsigned i=0;i<sizeof(data);++i) { CHECK(data[i]==chunk); }
    }
    CHECK(lfs_file_close(&s_extra_lfs,&s_extra_file)==0);
    CHECK(lfs_unmount(&s_extra_lfs)==0);
    memset(data,0xA5,sizeof(data));
    /* Last filesystem block: page splitting and exact partition boundary. */
    CHECK(lfs_flash_bd_prepare_write()==FSP_SUCCESS);
    CHECK(c->erase(c,c->block_count-1U)==0);
    CHECK(c->prog(c,c->block_count-1U,240U,data,sizeof(data))==0);
    memset(data,0,sizeof(data)); CHECK(c->read(c,c->block_count-1U,240U,data,sizeof(data))==0);
    for(unsigned i=0;i<sizeof(data);++i) { CHECK(data[i]==0xA5U); }
    for(uint32_t i=POCKET_FS_SIZE;i<W25Q64_CAPACITY;++i) { CHECK(NOR[i]==0x69U); }
    CHECK(c->sync(c)==0);
    CHECK(s_background_polls>0U);
    /* Run one injected failure per emulator run: error must stop future writes. */
    unsigned mode=*(volatile unsigned *)0x40000000UL;
    if (mode==0U)
    {
        s_stuck=true;
        CHECK(c->erase(c,c->block_count-2U)==LFS_ERR_IO);
        CHECK(lfs_flash_bd_last_error()==FSP_ERR_TIMEOUT);
    }
    else if (mode==1U)
    {
        CHECK(c->erase(c,c->block_count-2U)==0);
        s_ignore_program=true;
        CHECK(c->prog(c,c->block_count-2U,0U,data,16U)==LFS_ERR_IO);
        CHECK(lfs_flash_bd_last_error()==FSP_ERR_WRITE_FAILED);
    }
    else
    {
        NOR[(c->block_count-2U)*c->block_size]=0U;
        s_ignore_erase=true;
        CHECK(c->erase(c,c->block_count-2U)==LFS_ERR_IO);
        CHECK(lfs_flash_bd_last_error()==FSP_ERR_ERASE_FAILED);
    }
    e=s_erases;p=s_programs;
    CHECK(c->erase(c,0U)==LFS_ERR_IO && c->prog(c,0U,0U,data,16U)==LFS_ERR_IO);
    CHECK(s_erases==e && s_programs==p);
    background_service_set(NULL);
    return 0U;
}
