/**
 * The site's main navigation, as on the old Docusaurus navbar: Docs, API and
 * Changelog, then npm and GitHub. The header shows it on wide screens and the
 * phone menu lists it above the sidebar.
 */
export interface NavLink {
  label: string;
  href: string;
  /** The URL prefix the link owns; Docs owns every other docs page. */
  section?: string;
}

export const navLinks: NavLink[] = [
  { label: "Docs", href: "/getting-started/overview" },
  { label: "API", href: "/api/nitro-ui-godot", section: "/api" },
  { label: "Changelog", href: "/resources/changelog", section: "/resources/changelog" },
];

export const npmHref = "https://www.npmjs.com/package/nitro-ui-godot";

/** The link for `slug` (base-stripped, no trailing slash): none on the home page. */
export function activeNavLink(slug: string): NavLink | undefined {
  if (slug === "/") return undefined;
  const inSection = (section: string) => slug === section || slug.startsWith(`${section}/`);
  return navLinks.find((link) => link.section && inSection(link.section)) ?? navLinks[0];
}
