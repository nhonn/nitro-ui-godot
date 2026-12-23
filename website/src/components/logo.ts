/**
 * The site's logo, drawn once for every place it appears: the header and the
 * docs layout (Logo.astro) and the social cards (src/pages/og/_card.ts).
 * Replace the drawing here to rebrand them all. Keep it a single-colour
 * mark; each place fills it with its own text colour.
 */
export const logo = {
  /** The drawing's box; callers size it by height and keep the ratio. */
  width: 32,
  height: 32,
  paths: [
    // The "N" from public/favicon.svg.
    "M8.5 23.5V8.5H11.5L20.5 17.5V8.5H23.5V23.5H20.5L11.5 14.5V23.5Z",
    "M25 6A2.5 2.5 0 1 0 30 6A2.5 2.5 0 1 0 25 6Z",
  ],
};
