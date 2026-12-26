#include "parse.h"
#include "utils.h"
#include <curl/curl.h>
#include <string.h>
#include <strings.h>

static void print_usage(FILE *stream, const char *program) {
  fprintf(stream,
          "Usage: %s [OPTIONS]\n\n"
          "Run without options to choose interactively.\n\n"
          "Options:\n"
          "  --category CATEGORY  Set joke category (default: Any)\n"
          "                       Categories: Any, Programming, Misc, Dark, "
          "Pun, Spooky, Christmas\n"
          "  --offensive          Enable offensive jokes (off by default)\n"
          "  -h, --help           Show this help message\n",
          program);
}

static const char *find_category(const char *name) {
  static const char *const categories[] = {
      "Any", "Programming", "Misc", "Dark", "Pun", "Spooky", "Christmas"};

  for (size_t i = 0; i < sizeof(categories) / sizeof(categories[0]); i++) {
    if (strcasecmp(name, categories[i]) == 0) {
      return categories[i];
    }
  }
  return NULL;
}

int main(int argc, char *argv[]) {

  printVersion();

  int offensive = 0;
  const char *category = "Any";

  if (argc <= 1) {
    category = return_category();
    if (category == NULL) {
      return 1;
    }
    offensive = isOffensive();
  }

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--offensive") == 0) {
      offensive = 1;
    } else if (strcmp(argv[i], "--category") == 0) {
      if (i + 1 >= argc || argv[i + 1][0] == '-' || argv[i + 1][0] == '\0') {
        fprintf(stderr, "Error: --category requires a value.\n\n");
        print_usage(stderr, argv[0]);
        return 1;
      }
      category = find_category(argv[++i]);
      if (category == NULL) {
        fprintf(stderr, "Error: unknown category '%s'.\n\n", argv[i]);
        print_usage(stderr, argv[0]);
        return 1;
      }
    } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
      print_usage(stdout, argv[0]);
      return 0;
    } else {
      fprintf(stderr, "Error: unknown option '%s'.\n\n", argv[i]);
      print_usage(stderr, argv[0]);
      return 1;
    }
  }

  char *joke = NULL;
  int ret = 1;

  // setup curl
  CURL *curl;
  CURLcode res;
  struct MemoryChunk chunk = {0};
  curl_global_init(CURL_GLOBAL_ALL);
  curl = curl_easy_init();
  if (!curl) {
    fprintf(stderr, "Failed to create curl handle.\n");
    goto cleanup;
  }

  // url
  char url[512];
  const char *base = "https://v2.jokeapi.dev/joke/";
  const char *blacklist =
      "?blacklistFlags=nsfw,religious,political,racist,sexist,explicit";

  if (offensive == 0) {
    snprintf(url, sizeof(url), "%s%s%s", base, category, blacklist);
  } else {
    snprintf(url, sizeof(url), "%s%s", base, category);
  }

  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
  res = curl_easy_perform(curl);
  if (res != CURLE_OK) {
    fprintf(stderr, "curl_easy_perform() failed: %s\n",
            curl_easy_strerror(res));
    goto cleanup;
  }

  joke = return_joke(chunk.data);
  if (joke != NULL) {
    printf("%s\n", joke);
    free(joke);
    ret = 0;
  } else {
    goto cleanup;
  }

// curl cleanup
cleanup:
  curl_easy_cleanup(curl);
  free(chunk.data);
  curl_global_cleanup();

  return ret;
}
