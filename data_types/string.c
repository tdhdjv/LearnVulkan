#ifndef STRING_IMPL
#define STRING_IMPL

#include "../define.c"
#include "arena.c"
#include <string.h>

typedef struct {
  u32 length;
  u32 capacity;
} DynamicStringHeader;

typedef struct {
  u32 length;
} StringHeader;

#define STRING_HEADER_SIZE sizeof(StringHeader)
#define DYNAMIC_STRING_HEADER_SIZE sizeof(DynamicStringHeader)

typedef char* String;
typedef char* DynamicString;

char* string_create(Arena* arena, u32 length) {
  //We will be including the null terminated char into the string implmentation and therefore will allocate 1 more byte
  StringHeader* header = arena_alloc(arena, STRING_HEADER_SIZE + length + 1);
  header->length = length;

  char* data = (char*)((char*)header + STRING_HEADER_SIZE);
  data[length] = 0;
  return data;
}

char* string_create_from(Arena* arena, const char* string) {
  u32 length = strlen(string);

  //We will be including the null terminated char into the string implmentation and therefore will allocate 1 more byte
  StringHeader* header = arena_alloc(arena, STRING_HEADER_SIZE + length + 1);
  header->length = length;

  char* data = (char*)((char*)header + STRING_HEADER_SIZE);
  memcpy(data, string, length);
  data[length] = 0;
  return data;
}

char* dynamic_string_create(const char* string) {
  u32 length = strlen(string);
  //We will be including the null terminated char into the string implmentation and therefore will allocate 1 more byte
  DynamicStringHeader* header = malloc(DYNAMIC_STRING_HEADER_SIZE + length+1);
  header->length = length;
  header->capacity = length;

  char* data = (char*)((char*)header + DYNAMIC_STRING_HEADER_SIZE);
  //+1 is for copying the null terminator
  memcpy(data, string, length+1);
  return data;
}

u32 string_length(const char* string) {
  StringHeader* header = (StringHeader*)(string - STRING_HEADER_SIZE);
  return header->length;
}

b8 char_array_equals(const char* charArray1, const char* charArray2) {
  u32 length1 = strlen(charArray1);
  u32 length2 = strlen(charArray1);
  return length1 == length2 && *charArray1 == *charArray2 && !memcmp(charArray1, charArray2, length1); 
}

b8 string_equals(const char* stringA, const char* stringB) {
  return string_length(stringA) == string_length(stringB) && *stringA == *stringB && !memcmp(stringA, stringB, string_length(stringA)); 
}

void dynamic_string_grow(char** dynamicString, u32 newCapacity, const char* file, const u32 line) {
  DynamicStringHeader* previousHeader = (DynamicStringHeader*)(*dynamicString - DYNAMIC_STRING_HEADER_SIZE);
  DynamicStringHeader* newHeader = realloc(previousHeader, DYNAMIC_STRING_HEADER_SIZE + newCapacity+1);
  ASSERT(newHeader, file, line, "Failed to allocate\n");
  newHeader->capacity = newCapacity;
  void* data = ((char*)newHeader + DYNAMIC_STRING_HEADER_SIZE);
  *dynamicString = data;
}

u32 dynamic_string_length(const char* string) {
  DynamicStringHeader* header = (DynamicStringHeader*)(string - DYNAMIC_STRING_HEADER_SIZE);
  return header->length;
}

void dynamic_string_concatenate(char** dynamicString, const char* string, const char* file, const u32 line) {
  u32 stringLength = strlen(string);
  DynamicStringHeader* dynamicStringHeader = (DynamicStringHeader*)(*dynamicString - DYNAMIC_STRING_HEADER_SIZE);
  u32 previousLength = dynamicStringHeader->length;
  dynamicStringHeader->length += stringLength;
  if(dynamicStringHeader->capacity > dynamicStringHeader->length) {
    u32 newCapacity = dynamicStringHeader->capacity*2 > dynamicStringHeader->length ? dynamicStringHeader->capacity*2 : dynamicStringHeader->length;
    dynamic_string_grow(dynamicString, newCapacity, file, line);
  }
  memcpy(*dynamicString + previousLength, string, stringLength);
  (*dynamicString)[dynamicStringHeader->length] = '\0';
}

#endif
