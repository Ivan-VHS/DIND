# DIND — ChatGPT GIF and Video Prompt Pack

Use one prompt per shot or loop. Attach approved reference images directly in ChatGPT. Keep the prompt brief and production profile beside the resulting media.

## 1. Cinematic video shot

> Create a polished video shot for the DIND production project.
>
> **Project / sequence:** [project] / [sequence]  
> **Subject:** [character or object; exact silhouette and identity]  
> **Action:** [one primary action, with anticipation → key pose → follow-through → settle]  
> **Environment:** [location, time, set geometry and background details]  
> **Camera:** [shot size, angle, lens character, camera path and final framing]  
> **Light and palette:** [key/fill/rim direction, contrast and fixed palette]  
> **Duration / frame rate / aspect:** [seconds] / [FPS] / [ratio]  
> **Visual finish:** [anime, cinematic realism, motion graphics, stop motion, etc.]
>
> Preserve identity, anatomy, costume, materials, lighting direction, set geometry and camera geography throughout. Do not introduce unrequested characters, text, logos, scene cuts or effects. Make the main movement readable and physically coherent. Return the actual generated video when supported; otherwise state the limitation and provide a numbered frame sequence plan. Never claim an export exists unless the file is attached.

## 2. Seamless animated GIF

> Create a seamless looping animated GIF for [project].
>
> Subject: [subject]. Action: [a simple repeating action].  
> Canvas: [width × height], [aspect ratio]. Duration: [seconds].  
> Camera: [locked / declared movement]. Style: [visual style]. Palette: [palette].
>
> Keep the first and last motion phases continuous. The silhouette, proportions, background, light direction and colors must remain unchanged. Use clean easing and avoid flicker, jitter, morphing, duplicate details and unintended camera movement. Do not add text or watermarks. Return an animated GIF if available. If not, return a uniform sprite sheet with equally sized cells, no margins, gutters, labels, borders or cell numbers, plus the intended frame order and timing.

## 3. Character continuity sheet

> Create a reusable character continuity sheet for [character ID]. Show front, side and three-quarter views plus [approved expression/pose set]. The design must be internally consistent: same head shape, facial landmarks, body proportions, costume construction, colors, accessories and material response in every view. Use a neutral readable background. Do not invent alternate outfits or props. Treat the supplied reference as the identity authority; list any ambiguity instead of silently changing the design.

## 4. Shot continuation / reference-preserving revision

> Continue the same shot from the supplied approved reference. Preserve the same character identity, costume, proportions, environment layout, palette, lens character and lighting direction. Change only this action: [specific change]. Keep the camera position fixed unless the shot brief explicitly changes it. Do not redesign the subject, rewrite any visible text, add objects or change the scene. Return the changed frame/clip and note any unavoidable differences.

## 5. Negative constraints

Keep exclusions explicit and separate from the positive description. Typical DIND exclusions: identity drift, anatomy changes, extra fingers/limbs, duplicate subjects, flicker, frame-to-frame texture crawl, accidental cuts, unstable horizon, changing logos, unrequested text, watermarks, compression artifacts and inconsistent shadows.

## 6. Review prompt

> Review this generated sequence as a strict animation supervisor. Compare it with the approved character/style references and shot brief. Report frame ranges for identity drift, anatomy defects, flicker, lighting/background discontinuity, camera instability, unclear action, loop seam and technical defects. Separate visible defects from subjective style preferences. Do not invent defects that are not visible. Give each finding a severity and a concrete correction prompt.
