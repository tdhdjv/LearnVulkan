#include <check.h>
#include <stdlib.h>
#include "../define.c"
#include "../array.c"
#include "../dynamic_array.c"
#include "../stack.c"
#include "../queue.c"
#include "../string.c"

START_TEST(test_array) {
  Arena arena = arena_create(1<<20);
  u32* array = array_arena_alloc(&arena, u32, 10);
  for(u32 i = 0; i < 10; i++) {
    *array_index(u32, array, i) = i;
  }
  for(u32 i = 0; i < 10; i++) {
    ck_assert(*array_index(u32, array, i) == i);
  }
  ck_assert(array_length(array) == 10);
  arena_free(&arena);

}
END_TEST

START_TEST(test_dynamic_array) {
  u32* dynamicArray = dynamic_array_create(u32, 1);
  //append and index test
  for(u32 i = 0; i < 10; i++) {
    dynamic_array_append(u32, &dynamicArray, i);
  }
  for(u32 i = 0; i < 10; i++) {
    ck_assert(*dynamic_array_index(u32, dynamicArray, i) == i);
  }
  //length test
  ck_assert(dynamic_array_length(dynamicArray) == 10);
  //pop test
  for(u32 i = 0; i < 5; i++) {
    u32 temp;
    dynamic_array_pop(dynamicArray, &temp);
    ck_assert(temp == 9-i);
  }
  ck_assert(dynamic_array_length(dynamicArray) == 5);
  //insert test
  for(u32 i = 0; i < 10; i++) {
    dynamic_array_insert(u32, &dynamicArray, i, 2);
  }

  ck_assert(dynamic_array_length(dynamicArray) == 15);
  //remove test
  for(u32 i = 0; i < 10; i++) {
    u32 temp;
    dynamic_array_remove(dynamicArray, 2, &temp);
    ck_assert(temp == 9-i);
  }
  ck_assert(dynamic_array_length(dynamicArray) == 5);

  dynamic_array_destroy(dynamicArray);
}
END_TEST

START_TEST(test_stack) {
  Stack stack = stack_create(u32, 1);
  for(u32 i = 0; i < 10; i++) {
    stack_push(u32, &stack, i);
  }
  ck_assert(stack.length == 10);
  for(u32 i = 0; i < 10; i++) {
    u32 value = stack_pop(u32, &stack);
    ck_assert(value == 9-i);
  }
  ck_assert(stack.length == 0);
  stack_destroy(&stack);
}
END_TEST

START_TEST(test_queue) {
  Queue queue = queue_create(u32, 1);
  for(u32 i = 0; i < 10; i++) {
    queue_push(u32, &queue, i);
  }
  ck_assert(queue.length == 10);
  for(u32 i = 0; i < 10; i++) {
    u32 temp;
    queue_pop(&queue, &temp);
    ck_assert(temp == i);
  }
  ck_assert(queue.length == 0);
  queue_destroy(&queue);
}
END_TEST

START_TEST(test_string) {
  string_create("");
}
END_TEST

Suite* data_type_test_suite(void) {
  Suite* suite;
  TCase* core;

  suite = suite_create("Data Type");

  core = tcase_create("Core");
  tcase_add_test(core, test_array);
  tcase_add_test(core, test_dynamic_array);
  tcase_add_test(core, test_stack);
  tcase_add_test(core, test_string);
  suite_add_tcase(suite,core);

  return suite;
}

int main(void) {
  i32 failed;
  Suite* suite;
  SRunner *runner;

  suite = data_type_test_suite();
  runner = srunner_create(suite);

  srunner_run_all(runner, CK_NORMAL);
  failed = srunner_ntests_failed(runner);
  srunner_free(runner);

  return (failed == 0 ? EXIT_SUCCESS: EXIT_FAILURE);
}
