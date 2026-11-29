# avryj-printshop — gui design review 01

## 1. Workspace
Reviewed: yes

fwiw, printshop only uses inches, and on that note, i'd like a toggle for sizes, between inches, mm, cm, whatever the unit is. not quite sure what read status is. i see the example document dropdown and the zoom are above the view panel, having those in the image viewing panel might be more intuitive (as well as having ctrl+scroll working in there). additionally, perhaps having a collapsible directory panel that can switch between images in the same directory, rather than having to file->open every time.

## 2. Export
Reviewed: yes

export screen should have a checkbox for whether or not the next time the export screen file manager opens to either load to the same place as the last file or not. additionally, we should be able to perform batch formatting over multiple images at the same time. absolutely not to the "i understand the listed..." checkbox, lol. we do not get rid of the original. potentially do scaling on the export page, have the physical size and the resolution available for modification (she'd rather be able to change physical size and dpi though), as well as being able to change the dpi on this screen. gimp, for instance, has different scaling algorithms, so potentially we can add that. she uses low halo and cubic scaling, for instance. having information about those scaling types could be useful too. 

## 3. Precision print
Reviewed: yes

button to reset options. don't need a dropdown for changing resolution, that gets used to much it'll be annoying to have another step. The paper type and size congruence is an issue. any size should be able to be printed on any type of paper.

## 4. Multi-item sheet
Reviewed: yes

button to make all of them fit on the same page. should be able to print even if it doesn't tho. maybe a checkbox to force printing even if things don't all fit. also ability to drag them to different positions, and option to snap to grid

## 5. Color management
Reviewed: yes

add info about how each color format works, i'd love a image of how the gamut looks, like that graph thing that looks like a D. also preview of what it would look like in a different profile, if there would be any color changes

## 6. Printer diagnostics
Reviewed: yes

the job configuration table isn't readable because it's so wide dog. less white space between the details. also ur gay :)

## 7. Preferences & updates
Reviewed: yes

under updates it refers to the program as Printshop, which could be confused with ThePrintShop from broderbund, refer to it as Avryj Printshop
