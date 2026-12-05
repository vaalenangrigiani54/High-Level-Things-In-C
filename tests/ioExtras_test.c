#include <ioExtras.h>
#include <string.h>
#include "test.h"


// Temporary file with 'content', ready to be read
static FILE* inputFrom(const char* content) {
    FILE* stream = tmpfile();
    if (stream == NULL) return NULL;

    fputs(content, stream);
    rewind(stream);
    return stream;
}


static void test_readNumbers(void) {
    FILE* stream = inputFrom("42\n-7\n3.5\n");
    REQUIRE(stream != NULL);

    int32_t n32;
    int8_t n8;
    double x;
    CHECK(read_int32("", &n32, stream) && n32 == 42);
    CHECK(read_int8("", &n8, stream) && n8 == -7);
    CHECK(read_double64("", &x, stream) && x == 3.5);

    // End of input
    CHECK(!read_int32("", &n32, stream));

    fclose(stream);
}


static void test_readString(void) {
    FILE* stream = inputFrom("abc\nabcdefghijkl\nz");
    REQUIRE(stream != NULL);

    char buffer[8];
    CHECK(read_string("", buffer, sizeof(buffer), stream) && strcmp(buffer, "abc") == 0);

    // Truncated to the buffer size
    CHECK(read_string("", buffer, sizeof(buffer), stream) && strcmp(buffer, "abcdefg") == 0);

    char c;
    CHECK(read_character("", &c, stream));

    CHECK(!read_string(NULL, buffer, sizeof(buffer), stream));
    CHECK(!read_string("", buffer, 0, stream));

    fclose(stream);
}


static void test_reallocate(void) {
    int32_t* numbers = malloc(2 * sizeof(int32_t));
    REQUIRE(numbers != NULL);
    numbers[1] = 7;

    CHECK(reallocate((__ptr_t*) &numbers, 100 * sizeof(int32_t)) && numbers[1] == 7);
    CHECK(!reallocate((__ptr_t*) &numbers, 0));
    CHECK(!reallocate(NULL, 10));

    free(numbers);
}


int main(void) {
    RUN_TEST(test_readNumbers);
    RUN_TEST(test_readString);
    RUN_TEST(test_reallocate);
    return TEST_RESULT();
}
