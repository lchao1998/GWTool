function Component()
{
    // default constructor
}

Component.prototype.createOperations = function()
{
    try {
        // call the base create operations function
        component.createOperations();
        if (installer.value("os") =="win") {
            try {
                var userProfile = installer.environmentVariable("USERPROFILE");
                installer.setValue("UserProfile", userProfile);
                component.addOperation("CreateShortcut","@TargetDir@\\\\GWToolApp.exe","@UserProfile@\\\\Desktop\\\\GWToolApp.lnk");
            } catch (e) {
                // Do nothing if key doesn't exist
                print(e);
            }
        }
    } catch (e) {
        print(e);
    }
}
