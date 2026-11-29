/* mkref.c - SE3 reference values for the pyswisseph3 tests, computed with
 * direct calls of the SE3 C library (not through the Python wrapper).
 * For each test file, the values are printed in the order in which the
 * test asserts them, one per line: "<n> <value>".
 * Usage: mkref <test name>   (one test per process, so no state is shared)
 * Build and run from the repository root: see tests/reference/README.md.
 * Ephemeris path: libswe/ephe; the environment variable SE_EPHE_PATH has
 * priority (swe_set_ephe_path() in sweph.c).
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "swephexp.h"
#define EPHE "libswe/ephe"
static int n = 0;
static void pd(double d) { printf("%d %.17g\n", n++, d); }
static void pi(long i) { printf("%d %ld\n", n++, i); }
static void ps(const char *s) { printf("%d s:%s\n", n++, s); }
static void pdv(double *d, int k) { int i; for (i = 0; i < k; i++) pd(d[i]); }
/* calc, calc_ut, calc_pctr: len, retflags (twice), xx[0..5] */
static void t_calc(int which)
{
  double xx[6]; char serr[AS_MAXCH] = ""; int32 flags = SEFLG_SWIEPH | SEFLG_SPEED, ret;
  swe_set_ephe_path(EPHE);
  if (which == 0) ret = swe_calc(2452275.5, SE_SUN, flags, xx, serr);
  else if (which == 1) ret = swe_calc_ut(2452275.499255786, SE_SUN, flags, xx, serr);
  else ret = swe_calc_pctr(2452275.5, SE_MOON, SE_MERCURY, flags, xx, serr);
  pi(6); pi(ret); pi(ret); pdv(xx, 6);
}
static void t_azalt_refrac(void)
{
  double geo[3] = {12.1, 49.0, 330}, tjdut = 2454503.06, xx[6], xaz[3], xin[2], xout[3], dret[4];
  double atpress = 0, attemp = 30; char serr[AS_MAXCH] = "";
  swe_set_ephe_path(EPHE);
  swe_calc_ut(tjdut, SE_SUN, SEFLG_SWIEPH, xx, serr);
  swe_azalt(tjdut, SE_ECL2HOR, geo, atpress, attemp, xx, xaz);
  pd(xaz[0]); pd(xaz[1]); pd(xaz[2]);
  xin[0] = xaz[0]; xin[1] = xaz[1];
  swe_azalt_rev(tjdut, SE_HOR2ECL, geo, xin, xout);
  pd(xout[0]); pd(xout[1]);
  pd(swe_refrac(xaz[1], atpress, attemp, SE_TRUE_TO_APP));
  pd(swe_refrac_extended(xaz[1], geo[2], atpress, attemp, 10, SE_TRUE_TO_APP, dret));
  pi(4); pdv(dret, 4);
}
/* fixstar*: len, xx[0..5], name, retflags (twice) */
static void t_fixstar(int which)
{
  char star[SE_MAX_STNAME * 2 + 1]; double xx[6]; char serr[AS_MAXCH] = ""; int32 ret, flags;
  swe_set_ephe_path(EPHE);
  if (which < 2) { strcpy(star, "Sirius"); flags = SEFLG_SWIEPH | SEFLG_SPEED; }
  else { strcpy(star, "Polaris"); flags = SEFLG_SWIEPH | SEFLG_SPEED | SEFLG_EQUATORIAL; }
  if (which == 0) ret = swe_fixstar(star, 2452275.5, flags, xx, serr);
  else if (which == 1) ret = swe_fixstar2(star, 2452275.5, flags, xx, serr);
  else if (which == 2) ret = swe_fixstar_ut(star, 2452275.5, flags, xx, serr);
  else ret = swe_fixstar2_ut(star, 2452275.5, flags, xx, serr);
  pi(6); pdv(xx, 6); ps(star); pi(ret); pi(ret);
}
static void t_fixstar_mag(int which)
{
  char star[SE_MAX_STNAME * 2 + 1] = "Sirius"; double mag; char serr[AS_MAXCH] = "";
  swe_set_ephe_path(EPHE);
  if (which == 0) swe_fixstar_mag(star, &mag, serr); else swe_fixstar2_mag(star, &mag, serr);
  pd(mag); ps(star);
}
static void t_orbital_elements(void)
{
  double dret[50]; char serr[AS_MAXCH] = "";
  memset(dret, 0, sizeof(dret));
  swe_set_ephe_path(EPHE);
  swe_get_orbital_elements(2452275.5, SE_MERCURY, SEFLG_SWIEPH | SEFLG_HELCTR, dret, serr);
  pi(50); pdv(dret, 50);
}
static void t_heliacal_pheno_ut(void)
{
  double geo[3] = {121.34, 43.57, 100}, atmo[4] = {0, 0, 0, 0}, obs[6] = {0, 0, 0, 0, 0, 0}, darr[50];
  char obj[AS_MAXCH] = "Venus", serr[AS_MAXCH] = "";
  memset(darr, 0, sizeof(darr));
  swe_set_ephe_path(EPHE);
  swe_heliacal_pheno_ut(2452275.5, geo, atmo, obs, obj, SE_HELIACAL_RISING,
    SEFLG_SWIEPH | SE_HELFLAG_OPTICAL_PARAMS, darr, serr);
  pi(50); pdv(darr, 50);
}
static void t_vis_limit_mag(void)
{
  double geo[3] = {121.34, 43.57, 100}, atmo[4] = {0, 0, 0, 0}, obs[6] = {0, 0, 0, 0, 0, 0}, dret[10];
  char obj[AS_MAXCH] = "Venus", serr[AS_MAXCH] = ""; int32 res;
  memset(dret, 0, sizeof(dret));
  swe_set_ephe_path(EPHE);
  res = swe_vis_limit_mag(2452275.5, geo, atmo, obs, obj, SEFLG_SWIEPH | SE_HELFLAG_OPTICAL_PARAMS, dret, serr);
  pi(res); pi(10); pdv(dret, 10);
  /* test_name_unchanged: the name passed in is still "Venus" */
  ps("Venus");
}
static void t_helio_cross(int ut)
{
  double jdx; char serr[AS_MAXCH] = "";
  swe_set_ephe_path(EPHE);
  if (ut) swe_helio_cross_ut(SE_SATURN, 30, 2455334.0, SEFLG_SWIEPH, 0, &jdx, serr);
  else swe_helio_cross(SE_SATURN, 30, 2455334.0, SEFLG_SWIEPH, 0, &jdx, serr);
  pd(jdx);
}
static void t_solcross(int ut)
{
  char serr[AS_MAXCH] = "";
  swe_set_ephe_path(EPHE);
  if (ut) pd(swe_solcross_ut(30, 2455334.0, SEFLG_SWIEPH, serr));
  else pd(swe_solcross(30, 2455334.0, SEFLG_SWIEPH, serr));
}
/* houses: len(cusps) 13, len(ascmc) 8, cusps[1..12], ascmc[0..7];
 * ex2: also len 13, len 8 first, then speeds the same way */
static void t_houses(int which)
{
  double cusps[37], ascmc[10], csp[37], asp[10]; char serr[AS_MAXCH] = "";
  memset(cusps, 0, sizeof(cusps)); memset(ascmc, 0, sizeof(ascmc));
  memset(csp, 0, sizeof(csp)); memset(asp, 0, sizeof(asp));
  if (which == 0) swe_houses(2452275.499255786, 0, 0, 'P', cusps, ascmc);
  else if (which == 1) swe_houses_armc(0, 0, 23.4, 'P', cusps, ascmc);
  else if (which == 2) swe_houses_ex(2452275.499255786, 0, 0, 0, 'P', cusps, ascmc);
  else if (which == 3) swe_houses_ex2(2452275.499255786, 0, 43.23, 12.77, 'P', cusps, ascmc, csp, asp, serr);
  else swe_houses_armc_ex2(121.34, 43.57, 23.4, 'P', cusps, ascmc, csp, asp, serr);
  pi(13); pi(8);
  if (which >= 3) { pi(13); pi(8); }
  pdv(cusps + 1, 12); pdv(ascmc, 8);
  if (which >= 3) { pdv(csp + 1, 12); pdv(asp, 8); }
  /* test_gauquelin_lower_case (houses only): b'G' and b'g' give 36 sectors
   * plus the unused cusps[0], i.e. 37 values */
  if (which == 0) { pi(37); pi(37); }
}
static void t_lun_eclipse(void)
{
  double tret[10], attr[20], geo[3] = {12.1, 49.0, 330}, tjdut; char serr[AS_MAXCH] = ""; int32 r;
  int32 flags = SEFLG_SWIEPH;
  swe_set_ephe_path(EPHE);
  memset(tret, 0, sizeof(tret));
  r = swe_lun_eclipse_when(2454466.5, flags, 0, tret, 0, serr);
  pi(r); pi(10); pdv(tret, 10);
  tjdut = tret[0];
  memset(tret, 0, sizeof(tret)); memset(attr, 0, sizeof(attr));
  r = swe_lun_eclipse_when_loc(tjdut, flags, geo, tret, attr, 0, serr);
  pi(r); pi(10); pdv(tret, 10); pi(20); pdv(attr, 20);
  memset(attr, 0, sizeof(attr));
  r = swe_lun_eclipse_how(tjdut, flags, geo, attr, serr);
  pi(r); pi(20); pdv(attr, 20);
}
static void t_lun_occult(void)
{
  double tret[10], attr[20], geopos[10], tjdut, jd = 2454466.5; char serr[AS_MAXCH] = ""; int32 r;
  int32 flags = SEFLG_SWIEPH;
  swe_set_ephe_path(EPHE);
  memset(tret, 0, sizeof(tret));
  r = swe_lun_occult_when_glob(jd, SE_VENUS, NULL, flags, 0, tret, 0, serr);
  pi(r); pi(10); pdv(tret, 10);
  tjdut = tret[0];
  memset(geopos, 0, sizeof(geopos)); memset(attr, 0, sizeof(attr));
  r = swe_lun_occult_where(tjdut, SE_VENUS, NULL, flags, geopos, attr, serr);
  pi(r); pi(10); pdv(geopos, 10); pi(20); pdv(attr, 20);
  memset(tret, 0, sizeof(tret)); memset(attr, 0, sizeof(attr));
  r = swe_lun_occult_when_loc(jd, SE_VENUS, NULL, flags, geopos, tret, attr, 0, serr);
  pi(r); pi(10); pdv(tret, 10); pi(20); pdv(attr, 20);
}
static void t_sol_eclipse(void)
{
  double tret[10], attr[20], geopos[10], tjdut, jd = 2454466.5; char serr[AS_MAXCH] = ""; int32 r;
  int32 flags = SEFLG_SWIEPH;
  swe_set_ephe_path(EPHE);
  memset(tret, 0, sizeof(tret));
  r = swe_sol_eclipse_when_glob(jd, flags, 0, tret, 0, serr);
  pi(r); pi(10); pdv(tret, 10);
  tjdut = tret[0];
  memset(geopos, 0, sizeof(geopos)); memset(attr, 0, sizeof(attr));
  r = swe_sol_eclipse_where(tjdut, flags, geopos, attr, serr);
  pi(r); pi(10); pdv(geopos, 10); pi(20); pdv(attr, 20);
  memset(tret, 0, sizeof(tret)); memset(attr, 0, sizeof(attr));
  r = swe_sol_eclipse_when_loc(jd, flags, geopos, tret, attr, 0, serr);
  pi(r); pi(10); pdv(tret, 10); pi(20); pdv(attr, 20);
  memset(attr, 0, sizeof(attr));
  r = swe_sol_eclipse_how(tjdut, flags, geopos, attr, serr);
  pi(r); pi(20); pdv(attr, 20);
}
static void t_sid_topo(int topo)
{
  double xx[6], jd = swe_julday(2021, 8, 20, 12, SE_GREG_CAL); char serr[AS_MAXCH] = "";
  swe_set_ephe_path(EPHE);
  if (!topo) {
    swe_calc_ut(jd, SE_VENUS, SEFLG_SWIEPH | SEFLG_SPEED, xx, serr); pd(xx[0]);
    swe_set_sid_mode(SE_SIDM_LAHIRI, 0, 0);
    swe_calc_ut(jd, SE_VENUS, SEFLG_SWIEPH | SEFLG_SIDEREAL, xx, serr); pd(xx[0]);
  } else {
    swe_calc_ut(jd, SE_MOON, SEFLG_SWIEPH, xx, serr); pd(xx[0]);
    swe_set_topo(121.5, 25.05, 9);
    swe_calc_ut(jd, SE_MOON, SEFLG_SWIEPH | SEFLG_TOPOCTR, xx, serr); pd(xx[0]);
  }
}
static void t_split_deg(void)
{
  int32 fl[7] = {0, SE_SPLIT_DEG_ROUND_SEC, SE_SPLIT_DEG_ROUND_MIN, SE_SPLIT_DEG_ROUND_DEG,
    SE_SPLIT_DEG_ZODIACAL, SE_SPLIT_DEG_NAKSHATRA, SE_SPLIT_DEG_KEEP_SIGN};
  int32 i, d, m, s, sg; double sf;
  for (i = 0; i < 7; i++) {
    swe_split_deg(123.123, fl[i], &d, &m, &s, &sf, &sg);
    pi(d); pi(m); pi(s); pd(sf); pi(sg);
  }
}
static void t_version(void)
{
  char v[AS_MAXCH]; int a = 0, b = 0, c = 0, k;
  swe_version(v);
  k = sscanf(v, "%d.%d.%d", &a, &b, &c);
  pi(k); pi(a); pi(b); pi(c);
  printf("# version string %s\n", v);
}
static void t_tid_acc(void)
{
  double acc[15] = {SE_TIDAL_DE200, SE_TIDAL_DE403, SE_TIDAL_DE404, SE_TIDAL_DE405, SE_TIDAL_DE406,
    SE_TIDAL_DE421, SE_TIDAL_DE422, SE_TIDAL_DE430, SE_TIDAL_DE431, SE_TIDAL_DE441, SE_TIDAL_26,
    SE_TIDAL_STEPHENSON_2016, SE_TIDAL_DEFAULT, SE_TIDAL_SWIEPH, SE_TIDAL_JPLEPH};
  int i;
  swe_set_ephe_path(EPHE);
  for (i = 0; i < 15; i++) { swe_set_tid_acc(acc[i]); pd(swe_get_tid_acc()); }
}
static void t_get_tid_acc(void)
{
  swe_set_ephe_path(EPHE);
  pd(swe_get_tid_acc());
}
static void t_file_data(void)
{
  double xx[6], start = 0, end = 0; int denum = 0, f; const char *p; char serr[AS_MAXCH] = "";
  swe_set_ephe_path(EPHE);
  swe_calc(2452275.5, SE_SUN, SEFLG_SWIEPH, xx, serr);
  for (f = 0; f <= 4; f++) {
    p = swe_get_current_file_data(f, &start, &end, &denum);
    printf("# fno %d path '%s' start %.17g end %.17g denum %d\n", f, p ? p : "(null)", start, end, denum);
  }
  /* checked values: file number 0 (planets and Moon in SE3) */
  swe_get_current_file_data(0, &start, &end, &denum);
  pd(start); pd(end); pi(denum);
}
int main(int argc, char **argv)
{
  char *t = argc > 1 ? argv[1] : "";
  if (!strcmp(t, "calc")) t_calc(0);
  else if (!strcmp(t, "calc_ut")) t_calc(1);
  else if (!strcmp(t, "calc_pctr")) t_calc(2);
  else if (!strcmp(t, "azalt_refrac")) t_azalt_refrac();
  else if (!strcmp(t, "fixstar")) t_fixstar(0);
  else if (!strcmp(t, "fixstar2")) t_fixstar(1);
  else if (!strcmp(t, "fixstar_ut")) t_fixstar(2);
  else if (!strcmp(t, "fixstar2_ut")) t_fixstar(3);
  else if (!strcmp(t, "fixstar_mag")) t_fixstar_mag(0);
  else if (!strcmp(t, "fixstar2_mag")) t_fixstar_mag(1);
  else if (!strcmp(t, "get_orbital_elements")) t_orbital_elements();
  else if (!strcmp(t, "heliacal_pheno_ut")) t_heliacal_pheno_ut();
  else if (!strcmp(t, "vis_limit_mag")) t_vis_limit_mag();
  else if (!strcmp(t, "helio_cross")) t_helio_cross(0);
  else if (!strcmp(t, "helio_cross_ut")) t_helio_cross(1);
  else if (!strcmp(t, "solcross")) t_solcross(0);
  else if (!strcmp(t, "solcross_ut")) t_solcross(1);
  else if (!strcmp(t, "houses")) t_houses(0);
  else if (!strcmp(t, "houses_armc")) t_houses(1);
  else if (!strcmp(t, "houses_ex")) t_houses(2);
  else if (!strcmp(t, "houses_ex2")) t_houses(3);
  else if (!strcmp(t, "houses_armc_ex2")) t_houses(4);
  else if (!strcmp(t, "lun_eclipse")) t_lun_eclipse();
  else if (!strcmp(t, "lun_occult")) t_lun_occult();
  else if (!strcmp(t, "sol_eclipse")) t_sol_eclipse();
  else if (!strcmp(t, "set_sid_mode")) t_sid_topo(0);
  else if (!strcmp(t, "set_topo")) t_sid_topo(1);
  else if (!strcmp(t, "split_deg")) t_split_deg();
  else if (!strcmp(t, "version")) t_version();
  else if (!strcmp(t, "tid_acc")) t_tid_acc();
  else if (!strcmp(t, "get_tid_acc")) t_get_tid_acc();
  else if (!strcmp(t, "get_current_file_data")) t_file_data();
  else { fprintf(stderr, "unknown test %s\n", t); return 1; }
  return 0;
}
