# avryj-printshop — gui design review 02

## 1. Workspace
Reviewed: yes

put the unit conversion in the right panel, above is weird. the folder panel should probably have some way to navigate directories, whether that's a .. format or showing the other directories.

## 2. Export
Reviewed: yes

where's the export directory textbox/open dir button? that should be between the file name and the batch conversion button, with the remember last export button above the directory textbox/open directory button. . also no reset size button, just a single reset button should be between the back and review export button, and should just reset all the settings on the page to what it was originally.

## 3. Precision print
Reviewed: yes

for the inches don't include cm anywhere in the app, only add mm. maaaybe choosing which units are displayed can be added in the settings page.

## 4. Multi-item sheet
Reviewed: yes

this page should also have a reset all button. add item should open a file selector. button at the top to reset all items to their original size. button to automatically calculate how many items can fit on a page, and auto fill/add that item to fill the page.

## 5. Color management
Reviewed: yes

(no notes)

## 6. Printer diagnostics
Reviewed: yes

if there were errors, we should be able to see them/log them here.

## 7. Preferences & updates
Reviewed: yes

Have a selector for available unit options, change which ones are displayed, i.e. cm, mm, inches, exact pixel count, etc. if you're upscaling, should be able to set the maximum file size to be warned about, add a warning that can be overridden when that happens so it doesn't necessarily block a wanted operation.

## 8. Batch conversion
Reviewed: yes

should be able to select folder it's reading files from here by default. there's no way add more items, or delete items from this list. add estimated file sizes before and after. destination folder should have an open directory button.

## 9. Multipage documents
Reviewed: yes

should be able to remove individual pages. should be able to add pages from images. rearrange pages. 

## 10. Printer profiles
Reviewed: yes

should be able to edit saved configurations. how do we update this stuff, there's no editable fields. also, there's no button to open this page from the precision print page.

## 11. Pitch testing
Reviewed: yes

make mechanical pitch test , option for b&w or color. able to specify the size of the printed image. should be able to select dpi of pattern, horizontal and vertical

## 12. Lentigram inspector
Reviewed: yes

no notes dog. ada told me to write lgtm ?
