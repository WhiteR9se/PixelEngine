#include <limits.h>
#include <ctype.h>
#include <kernel/startup/configReader.h>
#include <justLibrary.h>
#include <string.h>

static EngineConfig globalConfig;

typedef enum ConfigSection
{
  SECTION_NONE = 0,
  SECTION_LOG,
  SECTION_MEMORY,
  SECTION_DISPLAY
}
ConfigSection;

JUST_API const EngineConfig* engineConfigGet(void)
{ return &globalConfig; }

static size_t skipSpacesAndComments(const char* BUFFER, size_t LEN, size_t POS)
{
  while (POS < LEN)
  {
    char c = BUFFER[POS];
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
    {
      POS++;
      continue;
    }

    if (c == '#' || c == ';')
    {
      while (POS < LEN && BUFFER[POS] != '\n')  POS++;
      continue;
    }

    break;
  }

  return POS;
}

static size_t findLineEnd(const char* BUFFER, size_t LEN, size_t START)
{
  size_t pos = START;
  while (pos < LEN && BUFFER[pos] != '\n') pos++;
  return pos;
}

static size_t trimRangeStart(const char* BUFFER, size_t START, size_t END)
{
  while (START < END && (BUFFER[START] == ' ' || BUFFER[START] == '\t' || BUFFER[START] == '\r'))
  { START++; }
  return START;
}

static size_t trimRangeEnd(const char* BUFFER, size_t START, size_t END)
{
  while (END > START && (BUFFER[END - 1] == ' ' || BUFFER[END - 1] == '\t' || BUFFER[END - 1] == '\r')) 
  { END--; }
  return END;
}

static void parseQuotedSlice(const char* BUF, size_t START, size_t END, const char** OUT_PTR)
{
  size_t s = trimRangeStart(BUF, START, END);
  size_t e = trimRangeEnd(BUF, s, END);

  if (e - s >= 2 && BUF[s] == '"' && BUF[e - 1] == '"')
  {
    s++;
    e--;
  }

  size_t sliceLen = e - s;
  char*  ptr      = JUST_MALLOC_TAGGED(sliceLen + 1, "CONFIG");
  JUST_ASSERT_DEBUG_MESSAGE(ptr != NULL, "[CONFIG READER] : Memory allocation failed");

  if (sliceLen > 0)
  {
    memcpy(ptr, &BUF[s], sliceLen);
  }
  ptr[sliceLen] = '\0';

  *OUT_PTR = ptr;
}

static bool parseByteSize(const char* BUF, size_t START, size_t END, size_t* OUT_BYTES)
{
  size_t s = trimRangeStart(BUF, START, END);
  size_t e = trimRangeEnd(BUF, s, END);
  if (s >= e || !isdigit((unsigned char)BUF[s]))
  {
    return false;
  }

  size_t numEnd = s;
  while (numEnd < e && isdigit((unsigned char)BUF[numEnd]))
  {
    numEnd++;
  }

  size_t len = numEnd - s;
  if (len >= 64)
  {
    return false;
  }

  char numBuf[64];
  memcpy(numBuf, &BUF[s], len);
  numBuf[len] = '\0';

  char* endPtr = NULL;
  unsigned long long baseVal = strtoull(numBuf, &endPtr, 10);
  if (endPtr != numBuf + len || baseVal == 0)
  {
    return false;
  }

  size_t sufStart = trimRangeStart(BUF, numEnd, e);
  size_t sufLen   = e - sufStart;
  unsigned long long multiplier = 1;

  if (sufLen == 0)
  {
    multiplier = 1;
  }
  else if (sufLen == 1 && (BUF[sufStart] == 'B' || BUF[sufStart] == 'b'))
  {
    multiplier = 1;
  }
  else if (sufLen == 2 && (BUF[sufStart] == 'K' || BUF[sufStart] == 'k') && (BUF[sufStart + 1] == 'B' || BUF[sufStart + 1] == 'b'))
  {
    multiplier = 1024ULL;
  }
  else if (sufLen == 2 && (BUF[sufStart] == 'M' || BUF[sufStart] == 'm') && (BUF[sufStart + 1] == 'B' || BUF[sufStart + 1] == 'b'))
  {
    multiplier = 1024ULL * 1024ULL;
  }
  else if (sufLen == 2 && (BUF[sufStart] == 'G' || BUF[sufStart] == 'g') && (BUF[sufStart + 1] == 'B' || BUF[sufStart + 1] == 'b'))
  {
    multiplier = 1024ULL * 1024ULL * 1024ULL;
  }
  else
  {
    return false;
  }

  if (baseVal > (ULLONG_MAX / multiplier))
  {
    return false;
  }

  *OUT_BYTES = (size_t)(baseVal * multiplier);
  return true;
}

static bool keyEquals(const char* BUF, size_t START, size_t END, const char* EXPECTED)
{
  size_t expLen = strlen(EXPECTED);
  return (END - START) == expLen && strncmp(&BUF[START], EXPECTED, expLen) == 0;
}

static void stripInlineComment(const char* BUF, size_t START, size_t* OUT_END)
{
  bool inQuotes = false;
  for (size_t i = START; i < *OUT_END; ++i)
  {
    if (BUF[i] == '"')
    {
      inQuotes = !inQuotes;
    }
    else if (!inQuotes && (BUF[i] == '#' || BUF[i] == ';'))
    {
      *OUT_END = i;
      break;
    }
  }
}

void engineConfigRead(const char* CONFIG_FILE_PATH)
{
  JUST_ASSERT_DEBUG_MESSAGE(CONFIG_FILE_PATH != NULL, "[CONFIG READER] : Cannot pass NULL as CONFIG_FILE_PATH");

  bool ok = justFileExists(CONFIG_FILE_PATH);
  JUST_ASSERT_MESSAGE(ok, "[CONFIG READER] : Could not find CONFIG_FILE_PATH, make sure correct path (relative) is passed");

  size_t read = 0;
  const char*  configContents;
  configContents = (const char*)justFileReadEntire(CONFIG_FILE_PATH, &read, "CONFIG");
  JUST_ASSERT_DEBUG_MESSAGE(configContents != NULL && read > 0, "[CONFIG READER] : The file is empty");

  memset(&globalConfig, 0, sizeof(EngineConfig));

  ConfigSection section = SECTION_NONE;
  size_t pos = 0;

  while (pos < read)
  {
    pos = skipSpacesAndComments(configContents, read, pos);
    if (pos >= read)
    {
      break;
    }

    size_t lineEnd      = findLineEnd(configContents, read, pos);
    size_t trimmedStart = trimRangeStart(configContents, pos, lineEnd);
    size_t trimmedEnd   = trimRangeEnd(configContents, trimmedStart, lineEnd);
    stripInlineComment(configContents, trimmedStart, &trimmedEnd);
    trimmedEnd = trimRangeEnd(configContents, trimmedStart, trimmedEnd);

    if (trimmedStart < trimmedEnd)
    {
      if (configContents[trimmedStart] == '[')
      {
        JUST_ASSERT_DEBUG_MESSAGE(configContents[trimmedEnd - 1] == ']', "[CONFIG READER] : Malformed section header, missing ']'");

        size_t secStart = trimmedStart + 1;
        size_t secEnd   = trimmedEnd - 1;

        if (keyEquals(configContents, secStart, secEnd, "LOG"))
        {
          section = SECTION_LOG;
        }
        else if (keyEquals(configContents, secStart, secEnd, "MEMORY"))
        {
          section = SECTION_MEMORY;
        }
        else if (keyEquals(configContents, secStart, secEnd, "DISPLAY"))
        {
          section = SECTION_DISPLAY;
        }
        else
        {
          section = SECTION_NONE;
        }
        JUST_ASSERT_MESSAGE(section != SECTION_NONE, "[CONFIG READER] : Unknown section encountered, ignoring");
      }
      else
      {
        const char* eqPtr = memchr(&configContents[trimmedStart], '=', trimmedEnd - trimmedStart);
        JUST_ASSERT_DEBUG_MESSAGE(eqPtr != NULL, "[CONFIG READER] : Expected '=' in key-value entry");

        size_t eqIndex  = (size_t)(eqPtr - configContents);
        size_t keyStart = trimmedStart;
        size_t keyEnd   = trimRangeEnd(configContents, keyStart, eqIndex);
        size_t valStart = trimRangeStart(configContents, eqIndex + 1, trimmedEnd);
        size_t valEnd   = trimmedEnd;

        JUST_ASSERT_DEBUG_MESSAGE(keyEnd > keyStart, "[CONFIG READER] : Empty key name");
        JUST_ASSERT_DEBUG_MESSAGE(valEnd > valStart, "[CONFIG READER] : Empty value");

        if (section == SECTION_LOG)
        {
          if (keyEquals(configContents, keyStart, keyEnd, "log_file"))
          {
            parseQuotedSlice(configContents, valStart, valEnd, &globalConfig.logConfig.logFilePath);
          }
        }
        else if (section == SECTION_MEMORY)
        {
          if (keyEquals(configContents, keyStart, keyEnd, "plugin_manager_budget"))
          {
            bool parsed = parseByteSize(configContents, valStart, valEnd, &globalConfig.memoryConfig.pluginManagerMemoryBudget);
            JUST_ASSERT_DEBUG_MESSAGE(parsed, "[CONFIG READER] : Invalid plugin_manager_budget value");
          }
          else if (keyEquals(configContents, keyStart, keyEnd, "ecs_world_budget"))
          {
            bool parsed = parseByteSize(configContents, valStart, valEnd, &globalConfig.memoryConfig.ecsWorldMemoryBudget);
            JUST_ASSERT_DEBUG_MESSAGE(parsed, "[CONFIG READER] : Invalid ecs_world_budget value");
          }
        }
        else if (section == SECTION_DISPLAY)
        {
          if (keyEquals(configContents, keyStart, keyEnd, "driver_path"))
          {
            parseQuotedSlice(configContents, valStart, valEnd, &globalConfig.displayConfig.displayDriverPath);
          }
        }
      }
    }

    pos = (lineEnd < read) ? (lineEnd + 1) : read;
  }

  JUST_FREE((void*)configContents);
  configContents = NULL;

  JUST_ASSERT_DEBUG_MESSAGE(globalConfig.logConfig.logFilePath != NULL, "[CONFIG READER] : Missing log_file in [LOG]");
  JUST_ASSERT_DEBUG_MESSAGE(globalConfig.memoryConfig.pluginManagerMemoryBudget > 0, "[CONFIG READER] : Missing plugin_manager_budget in [MEMORY]");
  JUST_ASSERT_DEBUG_MESSAGE(globalConfig.memoryConfig.ecsWorldMemoryBudget > 0, "[CONFIG READER] : Missing ecs_world_budget in [MEMORY]");
  JUST_ASSERT_DEBUG_MESSAGE(globalConfig.displayConfig.displayDriverPath != NULL, "[CONFIG READER] : Missing driver_path in [DISPLAY]");
}

JUST_LOCAL void engineConfigShutdown(void)
{
  if (globalConfig.logConfig.logFilePath)
  {
    JUST_FREE((void*)globalConfig.logConfig.logFilePath);
    globalConfig.logConfig.logFilePath = NULL;
  }
  if (globalConfig.displayConfig.displayDriverPath)
  {
    JUST_FREE((void*)globalConfig.displayConfig.displayDriverPath);
    globalConfig.displayConfig.displayDriverPath = NULL;
  }
}
