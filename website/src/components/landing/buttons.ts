/**
 * The old landing page's three pill buttons. Shared by the landing sections so
 * they stay identical; the docs use the Nimbus `LinkButton` variants instead.
 */
const pill =
  "inline-flex min-h-[42px] items-center justify-center gap-2 rounded-full px-6 py-[11px] text-sm font-semibold leading-[1.4] no-underline transition-colors hover:no-underline max-[479px]:min-h-11";

export const buttonPrimary = `${pill} border border-primary bg-primary text-primary-foreground hover:bg-primary-hover hover:text-primary-foreground`;
export const buttonSecondary = `${pill} border border-primary bg-transparent text-heading hover:bg-muted hover:text-heading`;
export const buttonTertiary = `${pill} shrink-0 border border-border bg-white text-[#0a0a0a] hover:bg-[#f7f8fa] hover:text-[#0a0a0a]`;
