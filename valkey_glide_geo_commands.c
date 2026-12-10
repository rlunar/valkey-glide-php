/*
  +----------------------------------------------------------------------+
  +----------------------------------------------------------------------+
  | Copyright (c) 2023-2025 The PHP Group                                |
  +----------------------------------------------------------------------+
  | This source file is subject to version 3.01 of the PHP license,      |
  | that is bundled with this package in the file LICENSE, and is        |
  | available through the world-wide-web at the following url:           |
  | http://www.php.net/license/3_01.txt                                  |
  | If you did not receive a copy of the PHP license and are unable to   |
  | obtain it through the world-wide-web, please send a note to          |
  | license@php.net so we can mail you a copy immediately.               |
  +----------------------------------------------------------------------+
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "command_response.h"
#include "include/glide_bindings.h"
#include "valkey_glide_commands_common.h"
#include "valkey_glide_geo_common.h"
#include "valkey_glide_prefix.h"
#include "valkey_glide_z_common.h"
extern zend_class_entry* ce;
extern char*             long_to_string(long value, size_t* len);
extern char*             double_to_string(double value, size_t* len);

/* Execute a GEOADD command using the Valkey Glide client */
int execute_geoadd_command(zval* object, int argc, zval* return_value, zend_class_entry* ce) {
    char*       key = NULL;
    size_t      key_len;
    zval*       z_args        = NULL;
    int         variadic_argc = 0;
    const void* glide_client  = NULL;


    /* Parse parameters */
    if (zend_parse_method_parameters(
            argc, object, "Os*", &object, ce, &key, &key_len, &z_args, &variadic_argc) == FAILURE) {
        return 0;
    }

    /* Check that we have the right number of arguments */
    if (variadic_argc < 3 || variadic_argc % 3 != 0) {
        php_error_docref(
            NULL, E_WARNING, "geoadd requires at least one longitude/latitude/member triplet");
        return 0;
    }

    /* Get ValkeyGlide object */
    valkey_glide_object* valkey_glide =
        VALKEY_GLIDE_PHP_ZVAL_GET_OBJECT(valkey_glide_object, object);
    glide_client = valkey_glide->glide_client;

    /* Check if we have a valid glide client */
    if (!glide_client) {
        return 0;
    }

    /* Initialize geo command arguments structure */
    geo_command_args_t args = {0};
    args.key                = key;
    args.key_len            = key_len;
    args.geo_args           = z_args;
    args.geo_args_count     = variadic_argc;

    /* Execute the generic command with appropriate result processor */
    int result = execute_geo_generic_command(
        valkey_glide, GeoAdd, &args, NULL, process_geo_int_result_async, return_value);

    /* Handle batch mode return value */
    if (valkey_glide->is_in_batch_mode) {
        ZVAL_COPY(return_value, object);
        return 1;
    }


    return result;
}

/* Execute a GEODIST command using the Valkey Glide client */
int execute_geodist_command(zval* object, int argc, zval* return_value, zend_class_entry* ce) {
    char *      key = NULL, *src = NULL, *dst = NULL, *unit = NULL;
    size_t      key_len, src_len, dst_len, unit_len         = 0;
    const void* glide_client = NULL;

    /* Parse parameters */
    if (zend_parse_method_parameters(argc,
                                     object,
                                     "Osss|s",
                                     &object,
                                     ce,
                                     &key,
                                     &key_len,
                                     &src,
                                     &src_len,
                                     &dst,
                                     &dst_len,
                                     &unit,
                                     &unit_len) == FAILURE) {
        return 0;
    }

    /* Get ValkeyGlide object */
    valkey_glide_object* valkey_glide =
        VALKEY_GLIDE_PHP_ZVAL_GET_OBJECT(valkey_glide_object, object);
    glide_client = valkey_glide->glide_client;

    /* Check if we have a valid glide client */
    if (!glide_client || !key || !src || !dst) {
        return 0;
    }

    /* Initialize geo command arguments structure */
    geo_command_args_t args = {0};
    args.key                = key;
    args.key_len            = key_len;
    args.src_member         = src;
    args.src_member_len     = src_len;
    args.dst_member         = dst;
    args.dst_member_len     = dst_len;
    args.unit               = unit;
    args.unit_len           = unit_len;

    /* Execute the generic command with appropriate result processor */
    int ret = execute_geo_generic_command(
        valkey_glide, GeoDist, &args, NULL, process_geo_double_result_async, return_value);

    /* Handle batch mode return value */
    if (valkey_glide->is_in_batch_mode) {
        ZVAL_COPY(return_value, object);
        return 1;
    }

    return ret;
}

/* Execute a GEOHASH command using the Valkey Glide client */
int execute_geohash_command(zval* object, int argc, zval* return_value, zend_class_entry* ce) {
    char*       key = NULL;
    size_t      key_len;
    zval*       z_args        = NULL;
    int         variadic_argc = 0;
    const void* glide_client  = NULL;

    /* Parse parameters */
    if (zend_parse_method_parameters(
            argc, object, "Os*", &object, ce, &key, &key_len, &z_args, &variadic_argc) == FAILURE) {
        return 0;
    }

    /* Check that we have at least one member */
    if (variadic_argc < 1) {
        php_error_docref(NULL, E_WARNING, "geohash requires at least one member");
        return 0;
    }

    /* Get ValkeyGlide object */
    valkey_glide_object* valkey_glide =
        VALKEY_GLIDE_PHP_ZVAL_GET_OBJECT(valkey_glide_object, object);
    glide_client = valkey_glide->glide_client;

    /* Check if we have a valid glide client */
    if (!glide_client) {
        return 0;
    }

    /* Initialize geo command arguments structure */
    geo_command_args_t args = {0};
    args.key                = key;
    args.key_len            = key_len;
    args.members            = z_args;
    args.member_count       = variadic_argc;


    /* Execute the generic command with appropriate result processor */
    int result = execute_geo_generic_command(
        valkey_glide, GeoHash, &args, NULL, process_geo_hash_result_async, return_value);
    /* Handle batch mode return value */
    if (valkey_glide->is_in_batch_mode) {
        ZVAL_COPY(return_value, object);
        return 1;
    }
    return result;
}

/* Execute a GEOPOS command using the Valkey Glide client */
int execute_geopos_command(zval* object, int argc, zval* return_value, zend_class_entry* ce) {
    char*       key = NULL;
    size_t      key_len;
    zval*       z_args        = NULL;
    int         variadic_argc = 0;
    const void* glide_client  = NULL;

    /* Parse parameters */
    if (zend_parse_method_parameters(
            argc, object, "Os*", &object, ce, &key, &key_len, &z_args, &variadic_argc) == FAILURE) {
        return 0;
    }

    /* Check that we have at least one member */
    if (variadic_argc < 1) {
        php_error_docref(NULL, E_WARNING, "geopos requires at least one member");
        return 0;
    }

    /* Get ValkeyGlide object */
    valkey_glide_object* valkey_glide =
        VALKEY_GLIDE_PHP_ZVAL_GET_OBJECT(valkey_glide_object, object);
    glide_client = valkey_glide->glide_client;

    /* Check if we have a valid glide client */
    if (!glide_client) {
        return 0;
    }

    /* Initialize geo command arguments structure */
    geo_command_args_t args = {0};
    args.key                = key;
    args.key_len            = key_len;
    args.members            = z_args;
    args.member_count       = variadic_argc;


    /* Execute the generic command with appropriate result processor */
    int result = execute_geo_generic_command(
        valkey_glide, GeoPos, &args, NULL, process_geo_pos_result_async, return_value);

    /* Handle batch mode return value */
    if (valkey_glide->is_in_batch_mode) {
        ZVAL_COPY(return_value, object);
        return 1;
    }
    return result;
}

/* GEOSEARCH implementation - now uses unified function */
int execute_geosearch_command(zval* object, int argc, zval* return_value, zend_class_entry* ce) {
    return execute_geosearch_unified(object, argc, return_value, ce, 0);
}

/* GEOSEARCHSTORE implementation - now uses unified function */
int execute_geosearchstore_command(zval*             object,
                                   int               argc,
                                   zval*             return_value,
                                   zend_class_entry* ce) {
    return execute_geosearch_unified(object, argc, return_value, ce, 1);
}

/* ====================================================================
 * GEORADIUS / GEORADIUS_RO / GEORADIUSBYMEMBER / GEORADIUSBYMEMBER_RO
 * ==================================================================== */

#define GEORADIUS_MAX_ARGS 15

/* Options accepted by the georadius*() methods, parsed as PHPRedis does */
typedef struct _georadius_opts_t {
    int          withcoord;
    int          withdist;
    int          withhash;
    int          sort; /* 0 none, 1 ASC, 2 DESC */
    zend_long    count;
    int          any;
    int          store; /* 0 none, 1 STORE, 2 STOREDIST */
    zend_string* store_key;
} georadius_opts_t;

static int parse_georadius_count(zval* optval, georadius_opts_t* opts) {
    if (Z_TYPE_P(optval) == IS_ARRAY) {
        zval* z_count = zend_hash_index_find(Z_ARRVAL_P(optval), 0);
        zval* z_any   = zend_hash_index_find(Z_ARRVAL_P(optval), 1);
        if (z_count) {
            if (Z_TYPE_P(z_count) != IS_LONG || Z_LVAL_P(z_count) <= 0) {
                goto error;
            }
            opts->count = Z_LVAL_P(z_count);
        }
        if (z_any) {
            opts->any = zend_is_true(z_any);
        }
        return 1;
    }

    if (Z_TYPE_P(optval) == IS_LONG && Z_LVAL_P(optval) > 0) {
        opts->count = Z_LVAL_P(optval);
        return 1;
    }

error:
    php_error_docref(NULL, E_WARNING, "Invalid COUNT value");
    return 0;
}

static int parse_georadius_opts(HashTable* ht, georadius_opts_t* opts) {
    zend_string* zkey;
    zval*        optval;

    ZEND_HASH_FOREACH_STR_KEY_VAL(ht, zkey, optval) {
        ZVAL_DEREF(optval);
        if (zkey) {
            if (zend_string_equals_literal_ci(zkey, "count")) {
                if (!parse_georadius_count(optval, opts)) {
                    return 0;
                }
            } else if (opts->store == 0) {
                if (zend_string_equals_literal_ci(zkey, "store")) {
                    opts->store = 1;
                } else if (zend_string_equals_literal_ci(zkey, "storedist")) {
                    opts->store = 2;
                }
                if (opts->store) {
                    opts->store_key = zval_get_string(optval);
                }
            }
        } else if (Z_TYPE_P(optval) == IS_STRING) {
            const char* opt = Z_STRVAL_P(optval);
            if (!strcasecmp(opt, "withcoord")) {
                opts->withcoord = 1;
            } else if (!strcasecmp(opt, "withdist")) {
                opts->withdist = 1;
            } else if (!strcasecmp(opt, "withhash")) {
                opts->withhash = 1;
            } else if (!strcasecmp(opt, "asc")) {
                opts->sort = 1;
            } else if (!strcasecmp(opt, "desc")) {
                opts->sort = 2;
            }
        }
    }
    ZEND_HASH_FOREACH_END();

    if (opts->store_key && (opts->withcoord || opts->withdist || opts->withhash)) {
        php_error_docref(
            NULL, E_WARNING, "STORE[DIST] is not compatible with WITHCOORD, WITHDIST or WITHHASH");
        return 0;
    }
    return 1;
}

/* The reply is returned as rawCommand() returns it, as in PHPRedis: a list of names, a list of
 * [name, dist?, hash?, [lng, lat]?] entries, or the stored count with STORE[DIST] */
static int process_georadius_result(CommandResponse* response, void* output, zval* return_value) {
    if (!response) {
        return 0;
    }
    return command_response_to_zval(
        response, return_value, COMMAND_RESPONSE_NOT_ASSOSIATIVE, false);
}

/* The FFI layer has no command mapping for the GeoRadius* request types, so the command is sent
 * as a custom command named by cmd_name. Custom commands are not prefixed automatically, so the
 * key and the STORE[DIST] destination get OPT_PREFIX here. */
static int execute_georadius_generic(zval*             object,
                                     int               argc,
                                     zval*             return_value,
                                     zend_class_entry* ce,
                                     const char*       cmd_name,
                                     int               by_member) {
    char *     key = NULL, *member = NULL, *unit = NULL;
    size_t     key_len = 0, member_len = 0, unit_len = 0;
    double     lng = 0, lat = 0, radius = 0;
    HashTable* opts_ht = NULL;

    if (by_member) {
        if (zend_parse_method_parameters(argc,
                                         object,
                                         "Ossds|h!",
                                         &object,
                                         ce,
                                         &key,
                                         &key_len,
                                         &member,
                                         &member_len,
                                         &radius,
                                         &unit,
                                         &unit_len,
                                         &opts_ht) == FAILURE) {
            return 0;
        }
    } else {
        if (zend_parse_method_parameters(argc,
                                         object,
                                         "Osddds|h!",
                                         &object,
                                         ce,
                                         &key,
                                         &key_len,
                                         &lng,
                                         &lat,
                                         &radius,
                                         &unit,
                                         &unit_len,
                                         &opts_ht) == FAILURE) {
            return 0;
        }
    }

    valkey_glide_object* valkey_glide =
        VALKEY_GLIDE_PHP_ZVAL_GET_OBJECT(valkey_glide_object, object);
    if (!valkey_glide || !valkey_glide->glide_client) {
        return 0;
    }

    georadius_opts_t opts = {0};
    if (opts_ht && !parse_georadius_opts(opts_ht, &opts)) {
        if (opts.store_key) {
            zend_string_release(opts.store_key);
        }
        return 0;
    }
    zend_string* prefixed_key = valkey_glide_prefix_key(valkey_glide, key, key_len);
    zend_string* prefixed_store =
        opts.store_key ? valkey_glide_prefix_key(
                             valkey_glide, ZSTR_VAL(opts.store_key), ZSTR_LEN(opts.store_key))
                       : NULL;


    uintptr_t     args[GEORADIUS_MAX_ARGS];
    unsigned long args_len[GEORADIUS_MAX_ARGS];
    char*         allocated[4];
    int           allocated_count = 0;
    unsigned long n               = 0;
    size_t        len;
    char*         str;

#define GEORADIUS_ADD(ptr, l)              \
    do {                                   \
        args[n]       = (uintptr_t) (ptr); \
        args_len[n++] = (l);               \
    } while (0)
#define GEORADIUS_ADD_LITERAL(lit) GEORADIUS_ADD(lit, sizeof(lit) - 1)
#define GEORADIUS_ADD_OWNED(s, l)           \
    do {                                    \
        allocated[allocated_count++] = (s); \
        GEORADIUS_ADD(s, l);                \
    } while (0)

    GEORADIUS_ADD(cmd_name, strlen(cmd_name));
    GEORADIUS_ADD(ZSTR_VAL(prefixed_key), ZSTR_LEN(prefixed_key));
    if (by_member) {
        GEORADIUS_ADD(member, member_len);
    } else {
        str = double_to_string(lng, &len);
        GEORADIUS_ADD_OWNED(str, len);
        str = double_to_string(lat, &len);
        GEORADIUS_ADD_OWNED(str, len);
    }
    str = double_to_string(radius, &len);
    GEORADIUS_ADD_OWNED(str, len);
    GEORADIUS_ADD(unit, unit_len);

    if (opts.withcoord) {
        GEORADIUS_ADD_LITERAL("WITHCOORD");
    }
    if (opts.withdist) {
        GEORADIUS_ADD_LITERAL("WITHDIST");
    }
    if (opts.withhash) {
        GEORADIUS_ADD_LITERAL("WITHHASH");
    }
    if (opts.sort == 1) {
        GEORADIUS_ADD_LITERAL("ASC");
    } else if (opts.sort == 2) {
        GEORADIUS_ADD_LITERAL("DESC");
    }
    if (opts.count) {
        GEORADIUS_ADD_LITERAL("COUNT");
        str = long_to_string(opts.count, &len);
        GEORADIUS_ADD_OWNED(str, len);
        if (opts.any) {
            GEORADIUS_ADD_LITERAL("ANY");
        }
    }
    if (opts.store_key) {
        if (opts.store == 1) {
            GEORADIUS_ADD_LITERAL("STORE");
        } else {
            GEORADIUS_ADD_LITERAL("STOREDIST");
        }
        GEORADIUS_ADD(ZSTR_VAL(prefixed_store), ZSTR_LEN(prefixed_store));
    }

#undef GEORADIUS_ADD_OWNED
#undef GEORADIUS_ADD_LITERAL
#undef GEORADIUS_ADD

    int status = 0;
    if (valkey_glide->is_in_batch_mode) {
        status = buffer_command_for_batch(
            valkey_glide, CustomCommand, args, args_len, n, NULL, process_georadius_result);
        if (status) {
            ZVAL_COPY(return_value, object);
        }
    } else {
        CommandResult* result =
            execute_command(valkey_glide->glide_client, CustomCommand, n, args, args_len);
        if (result) {
            if (result->command_error) {
                valkey_glide_record_command_error(valkey_glide, result);
            } else {
                status = process_georadius_result(result->response, NULL, return_value);
            }
            free_command_result(result);
        }
    }

    for (int i = 0; i < allocated_count; i++) {
        efree(allocated[i]);
    }
    zend_string_release(prefixed_key);
    if (prefixed_store) {
        zend_string_release(prefixed_store);
    }
    if (opts.store_key) {
        zend_string_release(opts.store_key);
    }
    return status;
}

int execute_georadius_command(zval* object, int argc, zval* return_value, zend_class_entry* ce) {
    return execute_georadius_generic(object, argc, return_value, ce, "GEORADIUS", 0);
}

int execute_georadius_ro_command(zval* object, int argc, zval* return_value, zend_class_entry* ce) {
    return execute_georadius_generic(object, argc, return_value, ce, "GEORADIUS_RO", 0);
}

int execute_georadiusbymember_command(zval*             object,
                                      int               argc,
                                      zval*             return_value,
                                      zend_class_entry* ce) {
    return execute_georadius_generic(object, argc, return_value, ce, "GEORADIUSBYMEMBER", 1);
}

int execute_georadiusbymember_ro_command(zval*             object,
                                         int               argc,
                                         zval*             return_value,
                                         zend_class_entry* ce) {
    return execute_georadius_generic(object, argc, return_value, ce, "GEORADIUSBYMEMBER_RO", 1);
}
