#include "basic_log.h"
#include "basic_uart.h"
#include "stdarg.h"
#include "string.h"
#include "stdio.h"

#if BASIC_LOG_USE
#define LOG_BUF_MAX_SIZE 128           // 适配更长日志，可按需调整
static char log_buf[LOG_BUF_MAX_SIZE]; // 静态缓冲区，减少栈占用

/**
 * @brief  数字补零（内部函数）
 * @param  str: 目标字符串
 * @param  len: 当前数字长度
 * @param  fix_len: 目标长度（补零后）
 * @retval 补零后的总长度
 */
static uint8_t num_pad_zero(char *str, uint8_t len, uint8_t fix_len)
{
    if (len >= fix_len || fix_len == 0)
        return len;

    // 右移现有字符，左侧补零
    for (int8_t i = len - 1; i >= 0; i--)
    {
        str[i + (fix_len - len)] = str[i];
    }
    // 填充前导零
    for (uint8_t i = 0; i < fix_len - len; i++)
    {
        str[i] = '0';
    }
    return fix_len;
}

/**
 * @brief  十进制整数转字符串（支持%d、%03d等补零格式）
 * @param  num: 待转换整数（支持正负数）
 * @param  str: 输出字符串
 * @param  fix_len: 补零长度（如%03d则fix_len=3）
 * @retval 转换后字符串长度
 */
static uint8_t int_to_str(int32_t num, char *str, uint8_t fix_len)
{
    uint8_t len = 0;
    uint8_t is_neg = 0;
    char temp[12] = {0}; // 适配int32_t最大范围（-2147483648~2147483647）

    // 处理负数
    if (num < 0)
    {
        is_neg = 1;
        num = (num == INT32_MIN) ? INT32_MAX : -num; // 规避INT32_MIN取反溢出
    }

    // 处理0值
    if (num == 0)
    {
        temp[len++] = '0';
    }
    else
    {
        // 数字逆序转字符
        while (num > 0 && len < sizeof(temp))
        {
            temp[len++] = (num % 10) + '0';
            num /= 10;
        }
    }

    // 逆序还原 + 补负号
    uint8_t num_len = len;
    len = (is_neg) ? 1 : 0;
    for (uint8_t i = 0; i < num_len; i++)
    {
        str[len++] = temp[num_len - 1 - i];
    }
    if (is_neg)
        str[0] = '-';

    // 补零（仅对数字部分补零，不含负号）
    if (fix_len > 0 && !is_neg)
    {
        len = num_pad_zero(str, len, fix_len);
    }
    else if (fix_len > 0 && is_neg)
    {
        // 负数补零：负号后补零（如%04d处理-12 → -0012）
        uint8_t digit_len = len - 1;
        digit_len = num_pad_zero(str + 1, digit_len, fix_len);
        len = 1 + digit_len;
    }

    return len;
}

/**
 * @brief  十六进制转字符串（支持%x/%X/%02x/%04X等格式）
 * @param  num: 待转换数（32位无符号，兼容8/16位）
 * @param  str: 输出字符串
 * @param  is_upper: 是否大写（1=大写，0=小写）
 * @param  fix_len: 补零长度（如%02x则fix_len=2）
 * @retval 转换后字符串长度
 */
static uint8_t hex_to_str(uint32_t num, char *str, uint8_t is_upper, uint8_t fix_len)
{
    const char hex_upper[] = "0123456789ABCDEF";
    const char hex_lower[] = "0123456789abcdef";
    const char *hex_tab = is_upper ? hex_upper : hex_lower;

    uint8_t len = 0;
    char temp[8] = {0}; // 32位整数最大8位十六进制

    // 处理0值
    if (num == 0)
    {
        temp[len++] = '0';
    }
    else
    {
        // 十六进制逆序转字符
        while (num > 0 && len < sizeof(temp))
        {
            temp[len++] = hex_tab[num & 0x0F];
            num >>= 4;
        }
    }

    // 逆序还原
    for (uint8_t i = 0; i < len; i++)
    {
        str[i] = temp[len - 1 - i];
    }

    // 补零（如%02x处理0x7 → 07）
    if (fix_len > 0)
    {
        len = num_pad_zero(str, len, fix_len);
    }

    return len;
}

/**
 * @brief  解析格式符（提取类型+补零长度，如%02x → 类型x，长度2）
 * @param  format: 格式字符串指针（指向%后的字符）
 * @param  type: 输出格式类型（d/x/X/s）
 * @param  fix_len: 输出补零长度
 * @retval 格式符解析长度（用于跳过已解析字符）
 */
static uint8_t parse_format(const char *format, char *type, uint8_t *fix_len)
{
    uint8_t parse_len = 0;
    *fix_len = 0;
    *type = 0;

    // 提取补零长度（如%02x中的2）
    while (format[parse_len] >= '0' && format[parse_len] <= '9')
    {
        *fix_len = (*fix_len) * 10 + (format[parse_len] - '0');
        parse_len++;
    }

    // 提取格式类型（d/x/X/s）
    if (format[parse_len] == 'd' || format[parse_len] == 'x' ||
        format[parse_len] == 'X' || format[parse_len] == 's')
    {
        *type = format[parse_len];
        parse_len++;
    }
    else
    {
        // 未知格式符，原样输出
        *type = format[parse_len];
        parse_len++;
    }

    return parse_len;
}
#endif

/**
 * @brief  轻量级日志打印函数（支持%d/%03d/%x/%X/%02x/%04X/%s）
 * @param  format: 格式化字符串（同printf）
 * @param  ...: 可变参数
 */
void basic_log(const char *format, ...)
{
#if BASIC_LOG_USE
    if (format == NULL)
        return;

    va_list args;
    va_start(args, format);
    memset(log_buf, 0, LOG_BUF_MAX_SIZE);
    uint8_t buf_pos = 0; // 缓冲区当前写入位置

    for (uint8_t i = 0; format[i] != '\0' && buf_pos < LOG_BUF_MAX_SIZE - 1; i++)
    {
        if (format[i] == '%')
        {
            i++; // 跳过%，解析后续格式符
            char fmt_type;
            uint8_t fix_len;
            uint8_t fmt_len = parse_format(&format[i], &fmt_type, &fix_len);
            i += (fmt_len - 1); // 跳过已解析的格式符

            // 根据格式类型处理参数
            uint8_t str_len = 0;
            switch (fmt_type)
            {
            case 'd':
            { // 十进制整数（支持%03d）
                int32_t num = va_arg(args, int32_t);
                str_len = int_to_str(num, log_buf + buf_pos, fix_len);
                break;
            }
            case 'x':
            { // 小写十六进制（支持%02x/%04x）
                uint32_t num = va_arg(args, uint32_t);
                str_len = hex_to_str(num, log_buf + buf_pos, 0, fix_len);
                break;
            }
            case 'X':
            { // 大写十六进制（支持%02X/%04X）
                uint32_t num = va_arg(args, uint32_t);
                str_len = hex_to_str(num, log_buf + buf_pos, 1, fix_len);
                break;
            }
            case 's':
            { // 字符串
                char *str = va_arg(args, char *);
                str = (str == NULL) ? "(null)" : str;
                str_len = strlen(str);
                // 防止缓冲区溢出
                if (buf_pos + str_len >= LOG_BUF_MAX_SIZE)
                {
                    str_len = LOG_BUF_MAX_SIZE - buf_pos - 1;
                }
                memcpy(log_buf + buf_pos, str, str_len);
                break;
            }
            default:
            { // 未知格式符/普通字符，原样输出
                log_buf[buf_pos++] = fmt_type;
                continue;
            }
            }

            // 更新缓冲区位置（检查溢出）
            if (buf_pos + str_len < LOG_BUF_MAX_SIZE)
            {
                buf_pos += str_len;
            }
            else
            {
                buf_pos = LOG_BUF_MAX_SIZE - 1; // 防止越界
            }
        }
        else
        {
            // 普通字符，直接写入缓冲区
            log_buf[buf_pos++] = format[i];
        }
    }
    va_end(args);

    // 串口发送日志（补充换行，方便查看）
    if (buf_pos > 0)
    {
        basic_uart_send((uint8_t *)log_buf, buf_pos, 100);
        const char newline[] = "\r\n";
        basic_uart_send((uint8_t *)newline, strlen(newline), 100);
    }
#endif
}

// 过滤日志函数（空实现，用于未启用的日志级别）
void basic_log_fliter(const char *format, ...)
{

}
