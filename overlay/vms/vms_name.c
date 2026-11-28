/* vms_name.c - is a file name from a diff safe on OpenVMS?

   name_is_valid() (src/pch.c) refuses a name that is absolute or has a ".."
   component, so that a diff cannot write outside the working directory.
   That is enough for Unix names.  On OpenVMS the C RTL also looks for other
   things at the start of a name (measured on x86-64 and Alpha):

     - an OpenVMS device, node or directory, as in "DEV:[DIR]x", "[-]x" or
       "LOGICAL:x", when the name has no slash before it;
     - a logical name as the first component of a Unix name ("LOGICAL/x"),
       or as the whole name ("LOGICAL").

   After the first slash the RTL takes all of these literally, and so it does
   after "./".  So only the first component has to be looked at.

   Part of the OpenVMS port of GNU patch (github.com/issinoho/vms-patch);
   distributed under the GNU General Public License, version 3 or later.  */

#include <config.h>

#include <stdbool.h>
#include <string.h>

#include <descrip.h>
#include <lnmdef.h>
#include <ssdef.h>
#include <starlet.h>

/* Whether the LEN bytes at S are a logical name, in either case.  Anything
   but a clear "no such name" counts as yes.  */
static bool
is_logical_name (char const *s, size_t len)
{
  $DESCRIPTOR (table, "LNM$FILE_DEV");
  struct dsc$descriptor_s name;
  unsigned int attr = LNM$M_CASE_BLIND;
  unsigned int status;

  if (len == 0 || len > LNM$C_NAMLENGTH)
    return false;               /* cannot be one */
  name.dsc$w_length = (unsigned short) len;
  name.dsc$b_dtype = DSC$K_DTYPE_T;
  name.dsc$b_class = DSC$K_CLASS_S;
  name.dsc$a_pointer = (char *) s;
  status = sys$trnlnm (&attr, &table, &name, 0, 0);
  return status != SS$_NOLOGNAM && status != SS$_IVLOGNAM;
}

bool
vms_name_is_safe (char const *name)
{
  size_t len = strcspn (name, "/");
  size_t base;

  /* "./" makes the RTL take the rest literally.  */
  if (len == 1 && name[0] == '.')
    return true;

  if (strcspn (name, ":[]<>\"") < len)
    return false;

  /* RMS also translates the name before a version number.  */
  if (is_logical_name (name, len))
    return false;
  base = strcspn (name, ";");
  return ! (base < len && is_logical_name (name, base));
}
