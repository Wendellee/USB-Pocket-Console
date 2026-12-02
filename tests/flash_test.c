#include "components/flash/w25q64.h"
#include "board/flash/flash_port.h"
#include "hal_data.h"
#include <stddef.h>
#define CHECK(x) do { if (!(x)) { return __LINE__; } } while (0)
qspi_instance_ctrl_t g_qspi_flash_ctrl;
const spi_flash_cfg_t g_qspi_flash_cfg = {0};
static unsigned s_reads, s_writes, s_closes, s_opens;
static uint8_t s_command;
static bool s_pending, s_wrong_id;
static fsp_err_t s_open_error, s_write_error, s_read_error;
uint32_t flash_tests_run(void);
void * memset(void * d, int v, size_t n);
void * memset(void * d, int v, size_t n) { unsigned char * p=d; while(n--) { *p++=(unsigned char)v; } return d; }
fsp_err_t R_QSPI_Open(spi_flash_ctrl_t * p, spi_flash_cfg_t const * const c)
{ (void)p; (void)c; ++s_opens; return s_open_error; }
fsp_err_t R_QSPI_Close(spi_flash_ctrl_t * p)
{ (void)p; ++s_closes; s_pending=false; return FSP_SUCCESS; }
fsp_err_t R_QSPI_DirectWrite(spi_flash_ctrl_t * p, uint8_t const * const data, uint32_t length, bool keep_cs)
{
    (void)p;
    if (s_pending || !keep_cs || length!=1U) { return FSP_ERR_INVALID_CALL; }
    ++s_writes; s_command=*data;
    if (s_write_error != FSP_SUCCESS) { return s_write_error; }
    s_pending=true; return FSP_SUCCESS;
}
fsp_err_t R_QSPI_DirectRead(spi_flash_ctrl_t * p, uint8_t * const data, uint32_t length)
{
    (void)p;
    if (!s_pending) { return FSP_ERR_INVALID_CALL; }
    ++s_reads; s_pending=false;
    if (s_read_error != FSP_SUCCESS) { return s_read_error; }
    if (s_command==0x9FU && length==3U)
    { data[0]=s_wrong_id?0xFFU:0xEFU; data[1]=0x40U; data[2]=0x17U; }
    else if (length==1U && s_command==0x05U) { data[0]=0x1FU; }
    else if (length==1U && s_command==0x35U) { data[0]=0x02U; }
    else if (length==1U && s_command==0x15U) { data[0]=0x60U; }
    else { return FSP_ERR_INVALID_ARGUMENT; }
    return FSP_SUCCESS;
}
uint32_t flash_tests_run(void)
{
    w25q64_info_t info;
    uint8_t byte;
    CHECK(w25q64_read_info(NULL)==FSP_ERR_INVALID_POINTER);
    CHECK(flash_port_read_register(0x05U,&byte,1U)==FSP_ERR_NOT_OPEN);
    s_open_error=FSP_ERR_IN_USE;
    CHECK(w25q64_init()==FSP_ERR_IN_USE);
    s_open_error=FSP_SUCCESS;
    CHECK(w25q64_init()==FSP_SUCCESS);
    unsigned opens=s_opens;
    CHECK(w25q64_init()==FSP_SUCCESS && s_opens==opens);
    CHECK(flash_port_read_register(0x06U,&byte,1U)==FSP_ERR_INVALID_ARGUMENT);
    CHECK(flash_port_read_register(0x05U,NULL,1U)==FSP_ERR_INVALID_ARGUMENT);
    CHECK(w25q64_read_info(&info)==FSP_SUCCESS);
    CHECK(info.expected_id && info.busy && info.write_enabled && info.quad_enabled);
    CHECK(info.sr1==0x1FU && info.sr2==2U && info.sr3==0x60U);
    CHECK(s_reads==4U && s_writes==4U && !s_pending);
    s_wrong_id=true;
    CHECK(w25q64_read_info(&info)==FSP_ERR_INVALID_DATA);
    CHECK(!info.expected_id && info.sr1==0U && s_reads==5U);
    s_wrong_id=false; s_read_error=FSP_ERR_ABORTED;
    CHECK(w25q64_read_info(&info)==FSP_ERR_ABORTED && s_closes==1U);
    CHECK(w25q64_read_info(&info)==FSP_ERR_NOT_OPEN);
    s_read_error=FSP_SUCCESS;
    CHECK(w25q64_init()==FSP_SUCCESS);
    s_write_error=FSP_ERR_WRITE_FAILED;
    CHECK(w25q64_read_info(&info)==FSP_ERR_WRITE_FAILED && s_closes==2U);
    s_write_error=FSP_SUCCESS;
    CHECK(w25q64_init()==FSP_SUCCESS);
    CHECK(w25q64_read_info(&info)==FSP_SUCCESS);
    return 0U;
}
