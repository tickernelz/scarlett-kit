#ifndef SK_SURVEY_H
#define SK_SURVEY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SK_SURVEY_ASSERT 1
#define SK_SURVEY_REFUSE 2
#define SK_SURVEY_FASTFAIL 3
#define SK_SURVEY_FAULT 4
#define SK_SURVEY_SEEN 5
#define SK_SURVEY_LOG 6

int sk_survey_attach(void);
int sk_survey_active(void);
void sk_survey_note(int kind, const char *label, uint64_t caller_rva, uint64_t value);

#ifdef __cplusplus
}
#endif

#endif
