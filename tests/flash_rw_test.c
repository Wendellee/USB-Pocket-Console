#include "app/demos/flash_write_demo.h"
#include "board/debug/debug_port.h"
#include "hal_data.h"
#include <stddef.h>
#define CHECK(x) do { if (!(x)) { return __LINE__; } } while (0)
qspi_instance_ctrl_t g_qspi_flash_ctrl;
const spi_flash_cfg_t g_qspi_flash_cfg = {0};
static uint8_t s_sr1, s_sr2, s_sr3, s_data[1280], s_command;
static uint32_t s_now, s_until, s_address, s_erases, s_pages, s_nv_writes;
static bool s_volatile, s_pending, s_ignore_unlock, s_bad_erase, s_stuck;
uint32_t flash_rw_tests_run(void);
void * memset(void * p, int v, size_t n);
void * memset(void * p, int v, size_t n) { unsigned char * q=p; while(n--) { *q++=(unsigned char)v; } return p; }
void debug_port_printf(const char * format, ...) { (void)format; }
static uint8_t * cell(uint32_t address)
{
    if (address >= 0x10F3U && address < 0x14F3U) { return &s_data[address - 0x10F3U]; }
    if (address >= 0x7FFF00U && address < 0x800000U) { return &s_data[1024U + address - 0x7FFF00U]; }
    return NULL;
}
static void refresh(void)
{ if ((s_sr1 & 1U) && !s_stuck && s_now >= s_until) { s_sr1 &= (uint8_t)~3U; } }
fsp_err_t R_QSPI_Open(spi_flash_ctrl_t * p, spi_flash_cfg_t const * const cfg)
{ (void)p; (void)cfg; R_QSPI->SFMPMD=0U; return FSP_SUCCESS; }
fsp_err_t R_QSPI_Close(spi_flash_ctrl_t * p) { (void)p; s_pending=false; return FSP_SUCCESS; }
fsp_err_t R_QSPI_DirectWrite(spi_flash_ctrl_t * p, const uint8_t * const tx, uint32_t n, bool reply)
{
    (void)p; refresh();
    if (s_pending) { return FSP_ERR_INVALID_CALL; }
    s_command=tx[0];
    if (reply)
    {
        if ((s_sr1 & 1U) && s_command!=0x05U) { return FSP_ERR_INVALID_CALL; }
        if (s_command==0x03U)
        {
            if (n!=4U || (s_sr1 & 1U)) { return FSP_ERR_INVALID_CALL; }
            s_address=((uint32_t)tx[1]<<16)|((uint32_t)tx[2]<<8)|tx[3];
        }
        else if (n!=1U) { return FSP_ERR_INVALID_ARGUMENT; }
        s_pending=true; return FSP_SUCCESS;
    }
    if (s_command==0x50U && n==1U) { s_volatile=true; return FSP_SUCCESS; }
    if (s_command==0x01U && n==2U && s_volatile)
    { if (!s_ignore_unlock && (R_QSPI->SFMPMD & R_QSPI_SFMPMD_SFMWPL_Msk)) { s_sr1=tx[1]; } s_volatile=false; return FSP_SUCCESS; }
    if (s_command==0x01U && n==3U && (s_sr1 & 2U))
    {
        if (!(R_QSPI->SFMPMD & R_QSPI_SFMPMD_SFMWPL_Msk)) { s_sr1 &= (uint8_t)~2U; return FSP_SUCCESS; }
        ++s_nv_writes;
        s_sr1=(uint8_t)(tx[1]|3U); s_sr2=tx[2]; s_until=s_now+20U;
        return FSP_SUCCESS;
    }
    if (s_command==0x06U && n==1U && !(s_sr1 & 1U)) { s_sr1|=2U; return FSP_SUCCESS; }
    if (s_command==0x04U && n==1U) { s_sr1 &= (uint8_t)~2U; return FSP_SUCCESS; }
    if (!(s_sr1 & 2U) || (s_sr1 & 0x1DU)) { return FSP_ERR_WRITE_FAILED; }
    if (s_command==0xC7U && n==1U)
    { ++s_erases; memset(s_data,0xFF,sizeof(s_data)); s_sr1|=1U; s_until=s_now+30U; return FSP_SUCCESS; }
    if (s_command==0x02U && n>4U && n<=260U)
    {
        uint32_t address=((uint32_t)tx[1]<<16)|((uint32_t)tx[2]<<8)|tx[3];
        if ((address%256U)+(n-4U)>256U) { return FSP_ERR_INVALID_ARGUMENT; }
        for (uint32_t i=4U;i<n;++i)
        {
            uint8_t * value=cell(address+i-4U);
            if (value==NULL) { return FSP_ERR_INVALID_ARGUMENT; }
            *value &= tx[i];
        }
        ++s_pages; s_sr1|=1U; s_until=s_now+2U; return FSP_SUCCESS;
    }
    return FSP_ERR_INVALID_ARGUMENT;
}
fsp_err_t R_QSPI_DirectRead(spi_flash_ctrl_t * p, uint8_t * const data, uint32_t n)
{
    (void)p;
    if (!s_pending) { return FSP_ERR_INVALID_CALL; }
    s_pending=false; refresh();
    if (s_command==0x9FU && n==3U) { data[0]=0xEFU; data[1]=0x40U; data[2]=0x17U; }
    else if (s_command==0x05U && n==1U) { data[0]=s_sr1; }
    else if (s_command==0x35U && n==1U) { data[0]=s_sr2; }
    else if (s_command==0x15U && n==1U) { data[0]=s_sr3; }
    else if (s_command==0x03U && s_address<W25Q64_CAPACITY && n<=W25Q64_CAPACITY-s_address)
    {
        for (uint32_t i=0;i<n;++i)
        {
            uint8_t * value=cell(s_address+i);
            data[i]=s_bad_erase && s_address+i==3U ? 0U : value==NULL ? 0xFFU : *value;
        }
    }
    else { return FSP_ERR_INVALID_ARGUMENT; }
    return FSP_SUCCESS;
}
static void reset(void)
{
    s_sr1=0x9CU; s_sr2=2U; s_sr3=0U; s_pending=false; s_volatile=false;
    s_ignore_unlock=false; s_bad_erase=false; s_stuck=false; s_erases=0U; s_pages=0U; s_nv_writes=0U;
}
uint32_t flash_rw_tests_run(void)
{
    reset(); s_now=100U;
    uint8_t before, enabled, disabled;
    CHECK(w25q64_init()==FSP_SUCCESS);
    CHECK((R_QSPI->SFMPMD & R_QSPI_SFMPMD_SFMWPL_Msk)!=0U);
    CHECK(w25q64_check_write_enable(&before,&enabled,&disabled)==FSP_SUCCESS);
    CHECK(before==0x9CU && enabled==0x9EU && disabled==0x9CU && s_erases==0U && s_pages==0U);
    /* Reproduce the board bug: WEL works with WP low, but WRSR is ignored. */
    R_QSPI->SFMPMD=0U;
    flash_write_start(++s_now); s_now+=3U; flash_write_update(s_now);
    CHECK(flash_write_result()->stage==FLASH_TEST_FAILED && s_sr1==0x9CU && s_erases==0U);
    R_QSPI->SFMPMD=R_QSPI_SFMPMD_SFMWPL_Msk;
    CHECK(w25q64_program_page_begin(255U,s_data,2U)==FSP_ERR_INVALID_ARGUMENT);
    CHECK(w25q64_read(W25Q64_CAPACITY,s_data,1U)==FSP_ERR_INVALID_ARGUMENT);
    flash_write_start(s_now);
    CHECK(flash_write_active());
    for (unsigned i=0;i<40000U && flash_write_active();++i) { flash_write_update(++s_now); }
    CHECK(flash_write_result()->stage==FLASH_TEST_PASS);
    CHECK(s_sr1==0x80U && s_sr2==2U && s_sr3==0U);
    CHECK(s_erases==1U && s_pages==6U && !s_pending);
    reset();
    flash_write_start_nonvolatile(++s_now);
    for (unsigned i=0;i<40000U && flash_write_active();++i) { flash_write_update(++s_now); }
    CHECK(flash_write_result()->stage==FLASH_TEST_PASS && s_nv_writes==1U);
    CHECK(s_sr1==0x80U && s_sr2==2U && s_erases==1U && s_pages==6U);
    reset(); s_stuck=true;
    flash_write_start_nonvolatile(++s_now); s_now+=1000U; flash_write_update(s_now);
    CHECK(flash_write_result()->error==FSP_ERR_TIMEOUT && s_erases==0U);
    reset(); s_sr2|=0x40U;
    flash_write_start(++s_now);
    CHECK(flash_write_result()->stage==FLASH_TEST_FAILED && s_erases==0U);
    reset(); s_ignore_unlock=true;
    flash_write_start(++s_now); s_now+=3U; flash_write_update(s_now);
    CHECK(flash_write_result()->stage==FLASH_TEST_FAILED && s_erases==0U);
    reset(); s_bad_erase=true;
    flash_write_start(++s_now);
    for (unsigned i=0;i<100U && flash_write_active();++i) { flash_write_update(++s_now); }
    CHECK(flash_write_result()->stage==FLASH_TEST_FAILED && flash_write_result()->offset==3U && s_pages==0U);
    reset(); s_stuck=true;
    flash_write_start(++s_now); s_now+=3U; flash_write_update(s_now);
    CHECK(flash_write_result()->stage==FLASH_TEST_ERASE_WAIT);
    s_now+=240000U; flash_write_update(s_now);
    CHECK(flash_write_result()->error==FSP_ERR_TIMEOUT && s_erases==1U);
    return 0U;
}
