# Comparison-driven rendering revision

Based on three successful 180 dpi canvas exports and the supplied original artwork JPEGs.

- Paint scene entries forward, not backward. The original artwork directly contradicts the prior assumption.
- Preserve odd-even compound path holes explicitly. The large green oval is two closed cubic subpaths.
- Apply candidate fitted-text vertical scale and match shaped fragment horizontal advance to the cached advance.
- Interpret the candidate text outline attributes, with explicit fidelity warnings.
- Recognize the ExtraBold suffix in a legacy font face name for weight selection. Missing-font warnings remain conservative.
- Apply the candidate headline gradient angle in object coordinates.
- Add a synthetic overlap/compound hole raster test.

Still unverified: the new native build, exact typography and outline units, headline warp, shadows, font availability, gradient angle sign and extent, and final rendering equivalence. No new dependencies. The two cigarette documents differ only in five bytes in the active scene record, after their drawable entries; the current renders are byte-identical. The meanings of these trailing fields remain unknown.
