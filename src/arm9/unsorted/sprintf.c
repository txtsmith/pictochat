// flags: -O4,p
#include "include/msl_printf.h"
#include "include/nds/types.h"
#include "include/msl_string.h"

#pragma push
#pragma thumb on

typedef struct { char *buffer; unsigned int size; unsigned int length; } StringSink;

void *__StringWrite(void *arg, const char *text, unsigned int count)
{
    StringSink *sink = (StringSink *)arg;
    unsigned int n = sink->length + count > sink->size ? sink->size - sink->length : count;

    memcpy(sink->buffer + sink->length, text, n);
    sink->length += n;
    return (void *)1;
}
#pragma pop

#pragma push
#pragma thumb on

extern int __pformatter(void *(*writer)(void *, const char *, unsigned int), void *arg, const char *format, va_list args);

int vsnprintf(char *buffer, unsigned int size, const char *format, va_list args)
{
    StringSink sink;
    unsigned int length;

    sink.buffer = buffer;
    sink.size = size;
    sink.length = 0;
    length = __pformatter(__StringWrite, &sink, format, args);
    if (buffer != NULL) {
        if (length < size) {
            buffer[length] = 0;
        } else if (size != 0) {
            (buffer + size)[-1] = 0;
        }
    }
    return length;
}
#pragma pop

/* sprintf: vsnprintf with no length limit. */
int sprintf(char *s, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    return vsnprintf(s, -1, format, args);
}
