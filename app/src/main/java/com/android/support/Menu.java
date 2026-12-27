//Please don't replace listeners with lambda!

package com.android.support;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.Service;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.res.ColorStateList;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.graphics.PorterDuff;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.text.Html;
import android.text.InputFilter;
import android.text.InputType;
import android.text.TextUtils;
import android.text.method.DigitsKeyListener;
import android.util.Base64;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.view.inputmethod.InputMethodManager;
import android.webkit.WebView;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.CompoundButton;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.RelativeLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;
import android.graphics.PorterDuffColorFilter;

import android.graphics.Typeface;
import android.content.res.AssetManager;

import java.util.Arrays;
import java.util.LinkedList;
import java.util.List;



import android.app.AlertDialog;
import android.graphics.Color;
import android.os.Build;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.View;
import android.view.ViewGroup;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.TextView;
import android.app.AlertDialog;
import android.graphics.Color;
import android.os.Build;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.View;
import android.view.ViewGroup;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.TextView;
import android.graphics.drawable.ColorDrawable;






import android.animation.ValueAnimator;
import android.view.animation.AccelerateDecelerateInterpolator;
import android.widget.LinearLayout;
import android.widget.Button;
import android.view.View;
import android.graphics.Color;
import android.graphics.Typeface;
import android.view.Gravity;
import android.content.Context;

import static android.view.ViewGroup.LayoutParams.WRAP_CONTENT;
import static android.view.ViewGroup.LayoutParams.MATCH_PARENT;
import static android.widget.RelativeLayout.ALIGN_PARENT_LEFT;
import static android.widget.RelativeLayout.ALIGN_PARENT_RIGHT;

import org.xml.sax.ErrorHandler;



public class Menu {
    //********** Here you can easly change the menu appearance **********//

    //region Variable
    public static final String TAG = "Mod_Menu"; //Tag for logcat
    private static volatile Menu activeMenu;

    // Called by native code on either the UI thread or an attached game thread.
    public static void Notify(final Context context, final String text) {
        if (context == null) return;
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override
            public void run() {
                Toast.makeText(context, text == null ? "Hexa SYBO" : text,
                        Toast.LENGTH_LONG).show();
            }
        });
    }

    public static boolean SetOpacity(float opacity) {
        final Menu menu = activeMenu;
        if (menu == null || menu.mRootContainer == null) return false;
        final float alpha = Math.max(0f, Math.min(1f, opacity));
        new Handler(Looper.getMainLooper()).post(new Runnable() {
            @Override
            public void run() {
                if (activeMenu == menu && menu.mRootContainer != null) {
                    menu.mRootContainer.setAlpha(alpha);
                }
            }
        });
        return true;
    }

    // Restarts only the floating menu service; it does not claim to restart the
    // game process.  Android can reject a background service start, which is
    // returned to native code as a visible fallback.
    public static boolean Restart(Context context) {
        if (context == null) return false;
        try {
            Intent intent = new Intent(context, Launcher.class);
            context.stopService(intent);
            return context.startService(intent) != null;
        } catch (Exception ignored) {
            return false;
        }
    }

    int TEXT_COLOR = Color.parseColor("#FF42A5F5");
    int TEXT_COLOR_2 = Color.parseColor("#FFFFFFFF");
    int BTN_COLOR = Color.parseColor("#202020");
    int MENU_BG_COLOR = Color.parseColor("#202020"); //#AARRGGBB
    int MENU_FEATURE_BG_COLOR = Color.parseColor("#202020"); //#AARRGGBB
    int MENU_WIDTH = 270;
    int MENU_HEIGHT = 190;
    int POS_X = 0;
    int POS_Y = 100;

    float MENU_CORNER = 4f;
    int ICON_SIZE = 55; //Change both width and height of image
    float ICON_ALPHA = 0.7f; //Transparent
    int ToggleON = Color.parseColor("#FF00BAFF");
    int ToggleOFF = Color.WHITE;
    int BtnON = Color.parseColor("#FF00BAFF");
    int BtnOFF = Color.parseColor("#7f0000");
	int LinkedList = Color.parseColor("#FF42A5F5");
    int LinkedList2 = Color.parseColor("#FF42A5F5");
    int CategoryBG = Color.parseColor("#2F3D4C");
    int SeekBarColor = Color.parseColor("#FF42A5F5");
    int SeekBarProgressColor = Color.parseColor("#FF42A5F5");
    int CheckBoxColor = Color.parseColor("#80CBC4");
    int RadioColor = Color.parseColor("#FFFFFF");
    String NumberTxtColor = "#FF42A5F5";
    //********************************************************************//

    RelativeLayout mCollapsed, mRootContainer;
    LinearLayout mExpanded, mods, mSettings, mCollapse;
    LinearLayout.LayoutParams scrlLLExpanded, scrlLL;
    WindowManager mWindowManager;
    WindowManager.LayoutParams vmParams;
    TextView title, subTitle, hexaText;
    ImageView startimage;
    FrameLayout rootFrame;
    ScrollView scrollView;
    boolean stopChecking, overlayRequired;
    private boolean windowAdded;
    private boolean destroyed;
    private final Handler menuHandler = new Handler(Looper.getMainLooper());
    private Runnable menuLoader;
    Context getContext;
	
    

    //initialize methods from the native library
    native void Init(Context context, TextView title, TextView subTitle);

    native String Icon();

    native String IconWebViewData();

    native String[] GetFeatureList();

    native String[] SettingsList();

    native boolean IsGameLibLoaded();
    
    /*private void MyToast(Context context, String text){
	TextView textView = new TextView(context);
	textView.setText(text);
	textView.setTypeface(Typeface.createFromAsset(getContext.getAssets(), "fonts/Ajaya.ttf"));
	textView.setPadding(20,10,20,10);
	textView.setTextColor(Color.WHITE);  //Toast Text Color
	GradientDrawable gd = new GradientDrawable();
	gd.setColor(Color.parseColor("#2F3D4C"));   //Background Color
    gd.setCornerRadii(new float[]{30, 30, 0, 0, 30, 30, 0, 0});
    gd.setStroke(3, Color.WHITE);  //Stroke Color
    textView.setBackgroundDrawable(gd);
		
    Toast toast = Toast.makeText(context,null,Toast.LENGTH_LONG);
    toast.setView(textView);
	toast.show();
}*/

    //Here we write the code for our Menu
    // Reference: https://www.androidhive.info/2016/11/android-floating-widget-like-facebook-chat-head/
    public Menu(Context context) {

        getContext = context;
        Preferences.context = context;
        rootFrame = new FrameLayout(context); // Global markup
        rootFrame.setOnTouchListener(onTouchListener());
        mRootContainer = new RelativeLayout(context); // Markup on which two markups of the icon and the menu itself will be placed
        mCollapsed = new RelativeLayout(context); // Markup of the icon (when the menu is minimized)
        mCollapsed.setVisibility(View.VISIBLE);
        mCollapsed.setAlpha(ICON_ALPHA);
		//MyToast(getContext, "Modded By HexaMods ");

        //********** The box of the mod menu **********
        mExpanded = new LinearLayout(context); // Menu markup (when the menu is expanded)
        mExpanded.setVisibility(View.GONE);
        mExpanded.setBackgroundColor(MENU_BG_COLOR);
        mExpanded.setOrientation(LinearLayout.VERTICAL);
        mExpanded.setPadding(1, 1, 1, 1); //So borders would be visible
        mExpanded.setLayoutParams(new LinearLayout.LayoutParams(dp(MENU_WIDTH), WRAP_CONTENT));
        GradientDrawable gdMenuBody = new GradientDrawable();
        gdMenuBody.setCornerRadius(MENU_CORNER); //Set corner
        gdMenuBody.setColor(MENU_BG_COLOR); //Set background color
        //gdMenuBody.setStroke(1, Color.parseColor("#32cb00")); //Set border
        mExpanded.setBackground(gdMenuBody); //Apply GradientDrawable to it

        //********** The icon to open mod menu **********
        startimage = new ImageView(context);
        startimage.setLayoutParams(new RelativeLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));
        int applyDimension = (int) TypedValue.applyDimension(1, ICON_SIZE, context.getResources().getDisplayMetrics()); //Icon size
        startimage.getLayoutParams().height = applyDimension;
        startimage.getLayoutParams().width = applyDimension;
        //startimage.requestLayout();
        startimage.setScaleType(ImageView.ScaleType.FIT_XY);
        byte[] decode = Base64.decode(Icon(), 0);
        startimage.setImageBitmap(BitmapFactory.decodeByteArray(decode, 0, decode.length));
        ((ViewGroup.MarginLayoutParams) startimage.getLayoutParams()).topMargin = convertDipToPixels(10);
        //Initialize event handlers for buttons, etc.
        startimage.setOnTouchListener(onTouchListener());
        startimage.setOnClickListener(new View.OnClickListener() {
            public void onClick(View view) {
                mCollapsed.setVisibility(View.GONE);
                mExpanded.setVisibility(View.VISIBLE);
                
            }
        });

        //********** The icon in Webview to open mod menu **********
        WebView wView = new WebView(context); //Icon size width=\"50\" height=\"50\"
        wView.setLayoutParams(new RelativeLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT));
        int applyDimension2 = (int) TypedValue.applyDimension(1, ICON_SIZE, context.getResources().getDisplayMetrics()); //Icon size
        wView.getLayoutParams().height = applyDimension2;
        wView.getLayoutParams().width = applyDimension2;
        wView.loadData("<html>" +
                "<head></head>" +
                "<body style=\"margin: 0; padding: 0\">" +
                "<img src=\"" + IconWebViewData() + "\" width=\"" + ICON_SIZE + "\" height=\"" + ICON_SIZE + "\" >" +
                "</body>" +
                "</html>", "text/html", "utf-8");
        wView.setBackgroundColor(0x00000000); //Transparent
        wView.setAlpha(ICON_ALPHA);
        
        wView.setOnTouchListener(onTouchListener());
        
        //** Settings icon **
        TextView settings = new TextView(context);
        settings.setText(Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.M ? "⚙" : "\uD83D\uDD27");
        settings.setTextColor(TEXT_COLOR);
        settings.setTypeface(Typeface.DEFAULT_BOLD);
        settings.setTextSize(20.0f);
        RelativeLayout.LayoutParams rlsettings = new RelativeLayout.LayoutParams(
            WRAP_CONTENT, WRAP_CONTENT
        );
        rlsettings.addRule(RelativeLayout.CENTER_IN_PARENT);
        settings.setLayoutParams(rlsettings);
        settings.setOnClickListener(new View.OnClickListener() {
                boolean settingsOpen;

                @Override
                public void onClick(View v) {
                    try {
                        settingsOpen = !settingsOpen;
                        if (settingsOpen) {
                            scrollView.removeView(mods);
                            scrollView.addView(mSettings);
                            scrollView.scrollTo(0, 0);
                        } else {
                            scrollView.removeView(mSettings);
                            scrollView.addView(mods);
                        }
                    } catch (IllegalStateException e) { }
                }
            });
        
        

       

        //********** Settings **********
        mSettings = new LinearLayout(context);
        mSettings.setOrientation(LinearLayout.VERTICAL);
        featureList(SettingsList(), mSettings);

        //********** Title **********
        RelativeLayout titleText = new RelativeLayout(context);
        titleText.setPadding(10, 5, 10, 5);
        titleText.setVerticalGravity(16);

        TextView title = new TextView(context);
        title.setTextColor(TEXT_COLOR);
        title.setTextSize(24.0f);
        title.setGravity(Gravity.CENTER);
        RelativeLayout.LayoutParams rl = new RelativeLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT);
        rl.addRule(RelativeLayout.CENTER_HORIZONTAL);
		Typeface face = Typeface.createFromAsset(context.getAssets(), "fonts/DaniGtg.ttf");
        title.setTypeface(face);
        title.setLayoutParams(rl);
        

        //********** Sub title **********
        TextView subTitle = new TextView(context);
        subTitle.setEllipsize(TextUtils.TruncateAt.MARQUEE);
        subTitle.setMarqueeRepeatLimit(-1);
        subTitle.setSingleLine(true);
        subTitle.setSelected(true);
        subTitle.setTextColor(TEXT_COLOR);
        subTitle.setTextSize(10.0f);
        subTitle.setGravity(Gravity.CENTER);
		Typeface face10 = Typeface.createFromAsset(context.getAssets(), "fonts/Ajaya.ttf");
        subTitle.setTypeface(face10);
        subTitle.setPadding(0, 0, 0, 5);
        

        //********** Mod menu feature list **********
        scrollView = new ScrollView(context);
        //Auto size. To set size manually, change the width and height example 500, 500
        scrlLL = new LinearLayout.LayoutParams(MATCH_PARENT, dp(MENU_HEIGHT));
        scrlLLExpanded = new LinearLayout.LayoutParams(mExpanded.getLayoutParams());
        scrlLLExpanded.weight = 1.0f;
        scrollView.setLayoutParams(Preferences.isExpanded ? scrlLLExpanded : scrlLL);
        scrollView.setBackgroundColor(MENU_FEATURE_BG_COLOR);
        mods = new LinearLayout(context);
        mods.setOrientation(LinearLayout.VERTICAL);

        //********** RelativeLayout for buttons **********
        RelativeLayout relativeLayout = new RelativeLayout(context);
        relativeLayout.setPadding(10, 3, 10, 3);
        relativeLayout.setVerticalGravity(Gravity.CENTER);

        //**********  Hide/Kill button **********
        RelativeLayout.LayoutParams lParamsHideBtn = new RelativeLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT);
        lParamsHideBtn.addRule(ALIGN_PARENT_LEFT);

        Button hideBtn = new Button(context);
        hideBtn.setLayoutParams(lParamsHideBtn);
        hideBtn.setBackgroundColor(Color.TRANSPARENT);
        hideBtn.setText("HIDE");
		Typeface face70 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniGtg.ttf");
		hideBtn.setTypeface(face70);
		hideBtn.setTextSize(18); // misal 12sp
        hideBtn.setTextColor(TEXT_COLOR);
        hideBtn.setOnClickListener(new View.OnClickListener() {
            public void onClick(View view) {
                mCollapsed.setVisibility(View.VISIBLE);
                mCollapsed.setAlpha(0);
                mExpanded.setVisibility(View.GONE);
                Toast.makeText(view.getContext(), "Icon hidden. Remember the hidden icon position", Toast.LENGTH_LONG).show();
            }
        });
        hideBtn.setOnLongClickListener(new View.OnLongClickListener() {
            public boolean onLongClick(View view) {
                Toast.makeText(view.getContext(), "Menu killed", Toast.LENGTH_LONG).show();
                removeWindow();
                return false;
            }
        });
        
        

        //********** Close button **********
        RelativeLayout.LayoutParams lParamsCloseBtn = new RelativeLayout.LayoutParams(WRAP_CONTENT, WRAP_CONTENT);
        lParamsCloseBtn.addRule(ALIGN_PARENT_RIGHT);

        Button closeBtn = new Button(context);
        closeBtn.setLayoutParams(lParamsCloseBtn);
        closeBtn.setBackgroundColor(Color.TRANSPARENT);
        closeBtn.setText("CLOSE");
		Typeface face20 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniGtg.ttf");
		closeBtn.setTypeface(face20);
		closeBtn.setTextSize(18);
        closeBtn.setTextColor(TEXT_COLOR);
        closeBtn.setOnClickListener(new View.OnClickListener() {
            public void onClick(View view) {
                mCollapsed.setVisibility(View.VISIBLE);
                mCollapsed.setAlpha(ICON_ALPHA);
                mExpanded.setVisibility(View.GONE);
            }
        });
        
        
        

         

        
        
		TextView titleBig = new TextView(context);
		titleBig.setText("🎮 Hexa Official | 1.5");
		titleBig.setTextColor(TEXT_COLOR);
		titleBig.setTypeface(Typeface.createFromAsset(context.getAssets(), "fonts/Ajaya.ttf"));
		titleBig.setTextSize(11f);
		titleBig.setGravity(Gravity.CENTER);
		titleBig.setPadding(0, 10, 0, 0);


	
		

        
        //** Adding view components **
        mRootContainer.addView(mCollapsed);
        mRootContainer.addView(mExpanded);
        if (IconWebViewData() != null) {
            mCollapsed.addView(wView);
        } else {
            mCollapsed.addView(startimage);
        }
        titleText.addView(title);
        mExpanded.addView(titleText);
        mExpanded.addView(subTitle);
        scrollView.addView(mods);
        mExpanded.addView(scrollView);
        mExpanded.addView(titleBig);
        relativeLayout.addView(hideBtn);
        relativeLayout.addView(settings);
        relativeLayout.addView(closeBtn);
        mExpanded.addView(relativeLayout);

        activeMenu = this;
        Init(context, title, subTitle);

       // createWatermark(context);
    }

    public void ShowMenu() {
        if (destroyed) return;
        if (mRootContainer.getParent() == null) {
            rootFrame.addView(mRootContainer);
        }

        if (menuLoader != null) {
            menuHandler.removeCallbacks(menuLoader);
        }
        menuLoader = new Runnable() {
            boolean viewLoaded = false;

            @Override
            public void run() {
                if (destroyed) return;
                //If the save preferences is enabled, it will check if game lib is loaded before starting menu
                //Comment the if-else code out except startService if you want to run the app and test preferences
                if (Preferences.loadPref && !IsGameLibLoaded() && !stopChecking) {
                    if (!viewLoaded) {
                        Category(mods, "Save preferences was been enabled. Waiting for game lib to be loaded...\n\nForce load menu may not apply mods instantly. You would need to reactivate them again");
                        Button(mods, -100, "Force load menu");
                        viewLoaded = true;
                    }
                    menuHandler.postDelayed(this, 600);
                } else {
                    mods.removeAllViews();
                    mCollapse = null;
                    featureList(GetFeatureList(), mods);
                }
            }
        };
        menuHandler.postDelayed(menuLoader, 500);
    }

    @SuppressLint("WrongConstant")
    public void SetWindowManagerWindowService() {
        //Variable to check later if the phone supports Draw over other apps permission
        int iparams = Build.VERSION.SDK_INT >= android.os.Build.VERSION_CODES.O ? 2038 : 2002;
        vmParams = new WindowManager.LayoutParams(WRAP_CONTENT, WRAP_CONTENT, iparams, 8, -3);
        //params = new WindowManager.LayoutParams(WindowManager.LayoutParams.LAST_APPLICATION_WINDOW, 8, -3);
        vmParams.gravity = 51;
        vmParams.x = POS_X;
        vmParams.y = POS_Y;

        mWindowManager = (WindowManager) getContext.getSystemService(getContext.WINDOW_SERVICE);
        mWindowManager.addView(rootFrame, vmParams);
        windowAdded = true;

        overlayRequired = true;
    }

    @SuppressLint("WrongConstant")
    public void SetWindowManagerActivity() {
        vmParams = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.WRAP_CONTENT,
                WindowManager.LayoutParams.WRAP_CONTENT,
                POS_X,//initialX
                POS_Y,//initialy
                WindowManager.LayoutParams.TYPE_APPLICATION,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE |
                        WindowManager.LayoutParams.FLAG_LAYOUT_IN_OVERSCAN |
                        WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN |
                        WindowManager.LayoutParams.FLAG_SPLIT_TOUCH,
                PixelFormat.TRANSPARENT
        );
        vmParams.gravity = 51;
        vmParams.x = POS_X;
        vmParams.y = POS_Y;

        mWindowManager = ((Activity) getContext).getWindowManager();
        mWindowManager.addView(rootFrame, vmParams);
        windowAdded = true;
    }

    private View.OnTouchListener onTouchListener() {
        return new View.OnTouchListener() {
            final View collapsedView = mCollapsed;
            final View expandedView = mExpanded;
            private float initialTouchX, initialTouchY;
            private int initialX, initialY;

            public boolean onTouch(View view, MotionEvent motionEvent) {
                switch (motionEvent.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        initialX = vmParams.x;
                        initialY = vmParams.y;
                        initialTouchX = motionEvent.getRawX();
                        initialTouchY = motionEvent.getRawY();
                        return true;
                    case MotionEvent.ACTION_UP:
                        int rawX = (int) (motionEvent.getRawX() - initialTouchX);
                        int rawY = (int) (motionEvent.getRawY() - initialTouchY);
                        mExpanded.setAlpha(1f);
                        mCollapsed.setAlpha(1f);
                        //The check for Xdiff <10 && YDiff< 10 because sometime elements moves a little while clicking.
                        //So that is click event.
                        if (rawX < 10 && rawY < 10 && isViewCollapsed()) {
                            //When user clicks on the image view of the collapsed layout,
                            //visibility of the collapsed layout will be changed to "View.GONE"
                            //and expanded view will become visible.
                            try {
                                collapsedView.setVisibility(View.GONE);
                                expandedView.setVisibility(View.VISIBLE);
                            } catch (NullPointerException e) {

                            }
                        }
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        mExpanded.setAlpha(0.5f);
                        mCollapsed.setAlpha(0.5f);
                        //Calculate the X and Y coordinates of the view.
                        vmParams.x = initialX + ((int) (motionEvent.getRawX() - initialTouchX));
                        vmParams.y = initialY + ((int) (motionEvent.getRawY() - initialTouchY));
                        //Update the layout with new X & Y coordinate
                        mWindowManager.updateViewLayout(rootFrame, vmParams);
                        return true;
                    default:
                        return false;
                }
            }
        };
    }

    private void featureList(String[] listFT, LinearLayout linearLayout) {
        //Currently looks messy right now. Let me know if you have improvements
        int featNum, subFeat = 0;
        LinearLayout llBak = linearLayout;

        for (int i = 0; i < listFT.length; i++) {
            boolean switchedOn = false;
            //Log.i("featureList", listFT[i]);
            String feature = listFT[i];
            if (feature.contains("_True")) {
                switchedOn = true;
                feature = feature.replaceFirst("_True", "");
            }

            linearLayout = llBak;
            if (feature.contains("CollapseAdd_")) {
                // CollapseAdd controls belong to the most recently declared
                // Collapse section.  Keep old/hand-written feature lists safe
                // even when they do not declare one.
                if (mCollapse != null) {
                    linearLayout = mCollapse;
                } else {
                    linearLayout = llBak;
                }
                feature = feature.replaceFirst("CollapseAdd_", "");
            }
            String[] str = feature.split("_");

            //Assign feature number
            if (TextUtils.isDigitsOnly(str[0]) || str[0].matches("-[0-9]*")) {
                featNum = Integer.parseInt(str[0]);
                feature = feature.replaceFirst(str[0] + "_", "");
                subFeat++;
            } else {
                //Subtract feature number. We don't want to count ButtonLink, Category, RichTextView and RichWebView
                featNum = i - subFeat;
            }
            String[] strSplit = feature.split("_");
            final String label = feature.substring(strSplit[0].length() + 1);
            switch (strSplit[0]) {
                case "Toggle":
                    linearLayout.addView(Switch(featNum, label, switchedOn));
                    break;
                case "SeekBar":
                    final int min = strSplit.length >= 4 ? Integer.parseInt(strSplit[2]) : 0;
                    final int max = strSplit.length >= 4 ? Integer.parseInt(strSplit[3])
                            : (strSplit.length == 3 ? Integer.parseInt(strSplit[2]) : 100);
                    linearLayout.addView(SeekBar(featNum, strSplit[1], min, max));
                    break;
                case "Button":
                    Button(linearLayout, featNum, label);
                    break;
                case "ButtonOnOff":
                    ButtonOnOff(linearLayout, featNum, label, switchedOn);
                    break;
                case "Spinner":
                    if (strSplit.length < 2) break;
                    TextView(linearLayout, strSplit[1]);
                    // Spinner values are the third token; label also contains
                    // the control name and must not be passed as the list.
                    String spinnerValues = strSplit.length > 2 ? strSplit[2] : "";
                    Spinner(linearLayout, featNum, strSplit[1], spinnerValues);
                    break;
                case "InputText":
                    InputText(linearLayout, featNum, label);
                    break;
                case "InputValue":
                    InputNum(linearLayout, featNum, label, 0);
                    break;
                case "CheckBox":
                    CheckBox(linearLayout, featNum, label, switchedOn);
                    break;
                case "RadioButton":
                    if (strSplit.length < 2) break;
                    String radioValues = strSplit.length > 2 ? strSplit[2] : "";
                    RadioButton(linearLayout, featNum, strSplit[1], radioValues);
                    break;
                case "Collapse":
                    Collapse(linearLayout, strSplit[1], switchedOn);
                    subFeat++;
                    break;
                case "ButtonLink":
                    subFeat++;
                    ButtonLink(linearLayout, strSplit[1], strSplit[2]);
                    break;
                case "Category":
                    subFeat++;
                    Category(linearLayout, strSplit[1]);
                    break;
                case "RichTextView":
                case "TextView":
                    subFeat++;
                    // Keep the complete label; feature names may contain spaces
                    // after the control prefix (unlike numeric control IDs).
                    TextView(linearLayout, label);
                    break;
                case "RichWebView":
                    subFeat++;
                    WebTextView(linearLayout, strSplit[1]);
                    break;
            }
        }
    }

    private View Switch(final int featNum, final String featName, boolean swiOn) {

        final android.graphics.drawable.GradientDrawable GD_THUMB= new  android.graphics.drawable.GradientDrawable();
        GD_THUMB.setSize(43, 43);
        GD_THUMB.setShape(1);
        GD_THUMB.setStroke(4, Color.parseColor("#FF42A5F5"));
        GD_THUMB.setColor(Color.parseColor("#3A3A3C"));

        final android.graphics.drawable.GradientDrawable GD_TRACK = new android.graphics.drawable.GradientDrawable();
        GD_TRACK.setSize(40, 10);
        GD_TRACK.setCornerRadius(100);
        GD_TRACK.setStroke(3, Color.parseColor("#FF42A5F5"));
        GD_TRACK.setColor(Color.parseColor("#202020"));

        final Switch switchR = new Switch(getContext);
        switchR.setText(featName);
        switchR.setTextColor(TEXT_COLOR_2);
        Typeface face30 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
        switchR.setTypeface(face30);
        switchR.setShadowLayer((float)999, (float)999, (float)999, Color.parseColor("#202020"));
        switchR.setPadding(10, 3, 3, 3);
        //switchR.setTypeface(null, Typeface.BOLD);
        switchR.setTextSize(14.0f);
        switchR.setShadowLayer(15.0f, 0.0f, 0.0f, Color.parseColor("#202020"));
        switchR.setBackgroundColor(Color.parseColor("#202020"));
        switchR.setThumbDrawable(GD_THUMB);
        switchR.setTrackDrawable(GD_TRACK);
        switchR.setLayoutParams(new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(40)));
        switchR.setTypeface(switchR.getTypeface(), Typeface.NORMAL);
        switchR.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
				public void onCheckedChanged(CompoundButton compoundButton, boolean bool) {
					if (bool) {
						GD_THUMB.setStroke(4, Color.parseColor("#FF42A5F5"));
						GD_THUMB.setColor(Color.parseColor("#3A3A3C"));

						GD_TRACK.setStroke(3, Color.parseColor("#FF42A5F5"));
						GD_TRACK.setColor(Color.parseColor("#202020"));
					} else {
						GD_THUMB.setStroke(4, Color.parseColor("#FF42A5F5"));
						GD_THUMB.setColor(Color.parseColor("#3A3A3C"));

						GD_TRACK.setStroke(3, Color.parseColor("#FF42A5F5"));
						GD_TRACK.setColor(Color.parseColor("#202020"));
					}
					Preferences.changeFeatureBool(featName, featNum, bool);
					switch (featNum) {
						case -1: //Save perferences
							Preferences.with(switchR.getContext()).writeBoolean(-1, bool);
							if (bool == false)
								Preferences.with(switchR.getContext()).clear(); //Clear perferences if switched off
							break;
						case -3:
							Preferences.isExpanded = bool;
							scrollView.setLayoutParams(bool ? scrlLLExpanded : scrlLL);
							break;
					}
				}
			});
        return switchR;
    }

    private View SeekBar(final int featNum, final String featName, final int min, int max) {
        int loadedProg = Preferences.loadPrefInt(featName, featNum);
        LinearLayout linearLayout = new LinearLayout(getContext);
        linearLayout.setPadding(14, 14, 14, 14);
        linearLayout.setOrientation(LinearLayout.VERTICAL);
        linearLayout.setGravity(Gravity.CENTER);

        final TextView textView = new TextView(getContext);
        textView.setTextSize(14.0f);
		Typeface face90 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
		textView.setTypeface(face90);
        textView.setText(Html.fromHtml(featName + " : <font color='" + LinkedList + "'>" + "Default"));
        textView.setTextColor(TEXT_COLOR);
        //textView.setShadowLayer(15.0f, 0.0f, 0.0f, Color.);


        SeekBar seekBar = new SeekBar(getContext);

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O)
            seekBar.setMin(min); //setMin for Oreo and above
        seekBar.getProgressDrawable().setColorFilter(Color.parseColor("#ffffffff"), PorterDuff.Mode.MULTIPLY);
        seekBar.getThumb().setColorFilter(Color.parseColor("#FF42A5F5"), PorterDuff.Mode.SCREEN);

        seekBar.setMax(max);
        seekBar.setMax(max);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O)
            seekBar.setMin(min); //setMin for Oreo and above
        seekBar.setProgress((loadedProg == 0) ? min : loadedProg);
        textView.setTextColor(Color.WHITE);
        seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            public void onStartTrackingTouch(SeekBar seekBar) {
            }

            public void onStopTrackingTouch(SeekBar seekBar) {
            }

            public void onProgressChanged(SeekBar seekBar, int i, boolean z)
            {
                seekBar.setProgress(i < min ? min : i);
                Preferences.changeFeatureInt(featName, featNum, i < min ? min : i);
                if (i == 0)
                {
                    textView.setText(Html.fromHtml(featName + " : <font color='" + LinkedList + "'>" + "Default"));
                }
                else
                {
                    textView.setText(Html.fromHtml(featName + " : <font color='" + LinkedList + "'>" + "x" + (i < min ? min : i)));
                }
            }
        });
        linearLayout.addView(textView);
        linearLayout.addView(seekBar);

        return linearLayout;
    }

    private void Button(LinearLayout linLayout, final int featNum, final String featName) {
		final Button button = new Button(getContext);

		LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
		);
		layoutParams.setMargins(10, 8, 10, 8);
		button.setLayoutParams(layoutParams);

		button.setText(Html.fromHtml(featName));
		Typeface face90 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
		button.setTypeface(face90);
		button.setAllCaps(false);
		button.setTextColor(Color.parseColor("#FFFFFFFF"));
		button.setTextSize(14f);

		final GradientDrawable drawable = new GradientDrawable();
		drawable.setShape(GradientDrawable.RECTANGLE);
		drawable.setColor(Color.parseColor("#3A3A3C"));
		drawable.setCornerRadius(40f); // ★ sudut tidak terlalu bulat
		drawable.setStroke(3, Color.parseColor("#FF42A5F5"));

		button.setBackground(drawable);

		button.setOnClickListener(new View.OnClickListener() {
				public void onClick(final View v) {

					if (featNum == 51) {
						AlertDialog.Builder confirmation = new AlertDialog.Builder(getContext);
						confirmation.setTitle("Reset SYBO save?");
						confirmation.setMessage("This deletes the current profile data. This cannot be undone.");
						confirmation.setNegativeButton("Cancel", null);
						confirmation.setPositiveButton("Reset", new DialogInterface.OnClickListener() {
							@Override
							public void onClick(DialogInterface dialog, int which) {
								Preferences.changeFeatureInt(featName, featNum, 0);
							}
						});
						AlertDialog dialog = confirmation.create();
						if (overlayRequired && dialog.getWindow() != null) {
							dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
						}
						dialog.show();
						return;
					}

					// ⭐⭐⭐ EFEK CAHAYA PUTIH YANG PASTI MUNCUL ⭐⭐⭐
					// simpan warna asli
					final int originalColor = Color.parseColor("#3A3A3C");

					// ubah ke putih transparan (cahaya)
					drawable.setColor(Color.parseColor("#44FFFFFF"));

					// kembalikan warna asli setelah 120ms
					v.postDelayed(new Runnable() {
							@Override
							public void run() {
								drawable.setColor(originalColor);
							}
						}, 120);

					// --- kode asli ---
					switch (featNum) {
						case -6:
							scrollView.removeView(mSettings);
							scrollView.addView(mods);
							break;
						case -100:
							stopChecking = true;
							break;
					}
					Preferences.changeFeatureInt(featName, featNum, 0);
					// -------------------
				}
			});

		linLayout.addView(button);
	}
	



    private void ButtonLink(LinearLayout linLayout, final String featName, final String url) {
        final Button button = new Button(getContext);
        LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT);
        layoutParams.setMargins(7, 5, 7, 5);
        button.setLayoutParams(layoutParams);
        button.setAllCaps(false); //Disable caps to support html
        button.setTextColor(TEXT_COLOR_2);
        button.setText(Html.fromHtml(featName));
        button.setBackgroundColor(BTN_COLOR);
        button.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                Intent intent = new Intent(Intent.ACTION_VIEW);
                intent.setFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                intent.setData(Uri.parse(url));
                getContext.startActivity(intent);
            }
        });
        linLayout.addView(button);
    }

    private void ButtonOnOff(LinearLayout linLayout, final int featNum, String featName, boolean switchedOn) {
    final Button button = new Button(getContext);
    LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT);
    layoutParams.setMargins(7, 5, 7, 5);
    button.setLayoutParams(layoutParams);
    button.setTextColor(TEXT_COLOR_2); // Warna default OFF = putih
	button.setTextSize(14f);

    Typeface face50 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
    button.setTypeface(face50);
    button.setAllCaps(false);

    final GradientDrawable drawable = new GradientDrawable();
    drawable.setCornerRadius(40f);
    drawable.setColor(Color.parseColor("#3A3A3C"));
    button.setBackground(drawable);

    final String finalfeatName = featName.replace("OnOff_", "");
    boolean isOn = Preferences.loadPrefBool(featName, featNum, switchedOn);

    if (isOn) {
        button.setText(Html.fromHtml(finalfeatName + ": ON"));
        drawable.setColor(TEXT_COLOR);

        button.setTextColor(Color.BLACK);   // ✅ hanya ini tambahan (warna hitam saat ON)

        isOn = false;
    } else {
        button.setText(Html.fromHtml(finalfeatName + ": OFF"));
        drawable.setColor(Color.parseColor("#3A3A3C"));

        button.setTextColor(TEXT_COLOR_2); // tetap putih OFF

        isOn = true;
    }

    final boolean finalIsOn = isOn;

    button.setOnClickListener(new View.OnClickListener() {
        boolean isOn = finalIsOn;

        @Override
        public void onClick(View v) {
            Preferences.changeFeatureBool(finalfeatName, featNum, isOn);

            if (isOn) {
                button.setText(Html.fromHtml(finalfeatName + ": ON"));
                drawable.setColor(TEXT_COLOR);

                button.setTextColor(Color.BLACK);   // ✅ warna text hitam saat ON

                isOn = false;
            } else {
                button.setText(Html.fromHtml(finalfeatName + ": OFF"));
                drawable.setColor(Color.parseColor("#3A3A3C"));

                button.setTextColor(TEXT_COLOR_2); // tetap putih saat OFF

                isOn = true;
            }
        }
    });

    linLayout.addView(button);
}
	
	


    private void Spinner(final LinearLayout parentLayout, final int featNum, final String featName, final String list) {
    final Context context = parentLayout.getContext();
    final List<String> itemsList = list == null || list.isEmpty()
            ? new LinkedList<String>()
            : new LinkedList<>(Arrays.asList(list.split(",")));

    LinearLayout mainLayout = new LinearLayout(context);
    mainLayout.setOrientation(LinearLayout.HORIZONTAL);
    mainLayout.setLayoutParams(new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            LinearLayout.LayoutParams.WRAP_CONTENT
    ));
    mainLayout.setPadding(dp(4), dp(4), dp(4), dp(4));

    final GradientDrawable border = new GradientDrawable();
    border.setColor(Color.parseColor("#3A3A3C"));
    border.setCornerRadius(dp(7));
    border.setStroke(3, Color.parseColor("#FF42A5F5"));

    final GradientDrawable field = new GradientDrawable();
    field.setColor(Color.WHITE);
    field.setCornerRadius(dp(7));
    field.setStroke(3, Color.parseColor("#FF42A5F5"));

    Button leftButton = new Button(context);
    leftButton.setText("<<");
    leftButton.setAllCaps(false);
    leftButton.setBackgroundDrawable(border);
    leftButton.setTextColor(Color.parseColor("#FFFFFFFF"));
    LinearLayout.LayoutParams leftParams = new LinearLayout.LayoutParams(dp(50), LinearLayout.LayoutParams.WRAP_CONTENT);
    leftParams.setMargins(dp(4), dp(0), dp(2), dp(4));
    leftButton.setLayoutParams(leftParams);

    final Button centerButton = new Button(context);
    centerButton.setAllCaps(false);
    centerButton.setBackgroundDrawable(field);
    centerButton.setTextColor(Color.BLACK);
    centerButton.setTextSize(14);
    Typeface face80 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
    centerButton.setTypeface(face80);
    //centerButton.setTypeface(Typeface.DEFAULT_BOLD);

    // 🔹 Tambahan supaya teks tidak melebar ke bawah kalau panjang
    centerButton.setSingleLine(true);
    centerButton.setEllipsize(TextUtils.TruncateAt.END);
    centerButton.setHorizontallyScrolling(true);
    centerButton.setMarqueeRepeatLimit(-1);
    centerButton.setSelected(true);
    centerButton.setGravity(Gravity.CENTER);

    centerButton.setLayoutParams(new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1));

    Button rightButton = new Button(context);
    rightButton.setText(">>");
    rightButton.setAllCaps(false);
    rightButton.setBackgroundDrawable(border);
    rightButton.setTextColor(Color.parseColor("#FFFFFFFF"));
    LinearLayout.LayoutParams rightParams = new LinearLayout.LayoutParams(dp(50), LinearLayout.LayoutParams.WRAP_CONTENT);
    rightParams.setMargins(dp(2), dp(0), dp(4), dp(4));
    rightButton.setLayoutParams(rightParams);

    int savedPos = Preferences.loadPrefInt(featName, featNum);
    if (savedPos < 0 || savedPos >= itemsList.size()) savedPos = 0;
    if (itemsList.size() > 0) centerButton.setText(itemsList.get(savedPos));
    else centerButton.setText("" + featName);

    final int[] currentIndex = new int[]{savedPos};

    final Runnable updateCenterText = new Runnable() {
        public void run() {
            if (itemsList.isEmpty()) return;
            currentIndex[0] = Math.max(0, Math.min(currentIndex[0], itemsList.size() - 1));
            centerButton.setText(itemsList.get(currentIndex[0]));
            Preferences.changeFeatureInt(featName, featNum, currentIndex[0]);
        }
    };

    leftButton.setOnClickListener(new View.OnClickListener() {
        @Override
        public void onClick(View v) {
            if (itemsList.size() == 0) return;
            if (currentIndex[0] > 0) {
                currentIndex[0]--;
                updateCenterText.run();
            }
        }
    });

    rightButton.setOnClickListener(new View.OnClickListener() {
        @Override
        public void onClick(View v) {
            if (itemsList.size() == 0) return;
            if (currentIndex[0] < itemsList.size() - 1) {
                currentIndex[0]++;
                updateCenterText.run();
            }
        }
    });

    centerButton.setOnClickListener(new View.OnClickListener() {
        @Override
        public void onClick(View v) {
            AlertDialog.Builder builder = new AlertDialog.Builder(context);
            builder.setTitle("Select Item");

            LinearLayout dialogLayout = new LinearLayout(context);
            dialogLayout.setOrientation(LinearLayout.VERTICAL);
            dialogLayout.setPadding(dp(16), dp(16), dp(16), 0);
            dialogLayout.setBackgroundColor(Color.WHITE);

            final EditText search = new EditText(context);
            search.setHint("Search by name...");
            search.setTextColor(Color.BLACK);
            search.setHintTextColor(Color.GRAY);
            search.setBackgroundColor(Color.TRANSPARENT);
            search.setPadding(dp(8), dp(8), dp(8), dp(8));

            // 🔸 Garis bawah cerah hitam seperti di foto kamu
            View divider = new View(context);
            LinearLayout.LayoutParams dividerParams = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT, dp(1));
            dividerParams.setMargins(0, 0, 0, 0);
            divider.setLayoutParams(dividerParams);
            divider.setBackgroundColor(Color.parseColor("#1A1A1A")); // ✅ CERAH HITAM

            final ListView listView = new ListView(context);
            final ArrayAdapter<String> adapter = new ArrayAdapter<String>(context, android.R.layout.simple_list_item_1, itemsList) {
                @Override
                public View getView(int position, View convertView, ViewGroup parent) {
                    TextView view = (TextView) super.getView(position, convertView, parent);
                    view.setTextColor(Color.BLACK);
                    view.setPadding(dp(12), dp(12), dp(12), dp(12));
                    return view;
                }
            };
            listView.setAdapter(adapter);

            listView.setPadding(0, 0, 0, 0);
            listView.setClipToPadding(false);

            LinearLayout.LayoutParams listParams = new LinearLayout.LayoutParams(
                    LinearLayout.LayoutParams.MATCH_PARENT,
                    0,
                    1
            );
            listView.setLayoutParams(listParams);

            dialogLayout.addView(search);
            dialogLayout.addView(divider);
            dialogLayout.addView(listView);
            builder.setView(dialogLayout);

            final AlertDialog dialog = builder.create();

            search.addTextChangedListener(new TextWatcher() {
                @Override public void beforeTextChanged(CharSequence s, int start, int count, int after) {}
                @Override public void onTextChanged(CharSequence s, int start, int before, int count) {
                    adapter.getFilter().filter(s);
                }
                @Override public void afterTextChanged(Editable s) {}
            });

            listView.setOnItemClickListener(new AdapterView.OnItemClickListener() {
                @Override
                public void onItemClick(AdapterView<?> parentView, View view, int position, long id) {
                    String selected = adapter.getItem(position);
                    currentIndex[0] = itemsList.indexOf(selected);
                    updateCenterText.run();
                    dialog.dismiss();
                }
            });

            if (Menu.this.overlayRequired) {
                if (Build.VERSION.SDK_INT >= 26)
                    dialog.getWindow().setType(2038);
                else
                    dialog.getWindow().setType(2002);
            }

            dialog.show();
        }
    });

    mainLayout.addView(leftButton);
    mainLayout.addView(centerButton);
    mainLayout.addView(rightButton);
    parentLayout.addView(mainLayout);
}


    
	
	
	
	
	
	
	
	
	private void InputNum(LinearLayout linLayout, final int featNum, final String featName, final int maxValue) {
		LinearLayout linearLayout = new LinearLayout(getContext);
		LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT);
		layoutParams.setMargins(7, 5, 7, 5);

		final Button button = new Button(getContext);

		// === Tambahan Stroke + Sudut Bulat ===
		GradientDrawable drawable = new GradientDrawable();
		drawable.setShape(GradientDrawable.RECTANGLE);
		drawable.setColor(Color.parseColor("#3A3A3C"));            // background mengikuti warna tombol asli
		drawable.setCornerRadius(40f);           // sudut bulat
		drawable.setStroke(3, Color.parseColor("#FF42A5F5"));      // stroke 3px putih
		button.setBackground(drawable);
		Typeface face90 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
		button.setTypeface(face90);
		button.setTextSize(14f);
		
		// =====================================

		int num = Preferences.loadPrefInt(featName, featNum);
		button.setText(Html.fromHtml(featName + ": <font color='" + NumberTxtColor + "'>" + ((num == 0) ? 1 : num) + "</font>"));
		button.setAllCaps(false);
		button.setLayoutParams(layoutParams);
		button.setTextColor(TEXT_COLOR_2);

		

		button.setOnClickListener(new View.OnClickListener() {
				@Override
				public void onClick(View view) {
					AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);
					final EditText editText = new EditText(getContext);
					if (maxValue != 0)
						editText.setHint("Max value: " + maxValue);
					editText.setInputType(InputType.TYPE_CLASS_NUMBER);
					editText.setKeyListener(DigitsKeyListener.getInstance("0123456789-"));
					InputFilter[] FilterArray = new InputFilter[1];
					FilterArray[0] = new InputFilter.LengthFilter(10);
					editText.setFilters(FilterArray);
					editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
							@Override
							public void onFocusChange(View v, boolean hasFocus) {
								InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
								if (hasFocus) {
									imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
								} else {
									imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
								}
							}
						});
					editText.requestFocus();

					alertName.setTitle("Input number");
					alertName.setView(editText);
					LinearLayout layoutName = new LinearLayout(getContext);
					layoutName.setOrientation(LinearLayout.VERTICAL);
					layoutName.addView(editText);
					alertName.setView(layoutName);

					alertName.setPositiveButton("OK", new DialogInterface.OnClickListener() {
							public void onClick(DialogInterface dialog, int whichButton) {
								int num;
								try {
									num = Integer.parseInt(TextUtils.isEmpty(editText.getText().toString()) ? "0" : editText.getText().toString());
									if (maxValue != 0 && num >= maxValue)
										num = maxValue;
								} catch (NumberFormatException ex) {
									if (maxValue != 0)
										num = maxValue;
									else
										num = 2147483640;
								}

								button.setText(Html.fromHtml(featName + ": <font color='" + NumberTxtColor + "'>" + num + "</font>"));
								Preferences.changeFeatureInt(featName, featNum, num);

								editText.setFocusable(false);
							}
						});

					alertName.setNegativeButton("Cancel", new DialogInterface.OnClickListener() {
							public void onClick(DialogInterface dialog, int whichButton) {
								InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
								imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
							}
						});

					if (overlayRequired) {
						AlertDialog dialog = alertName.create();
						dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
						dialog.show();
					} else {
						alertName.show();
					}
				}
			});

		linearLayout.addView(button);
		linLayout.addView(linearLayout);
	}
	
	


	


	
	
	
	



    private void InputText(LinearLayout linLayout, final int featNum, final String featName) {
        LinearLayout linearLayout = new LinearLayout(getContext);
        LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT);
        layoutParams.setMargins(7, 5, 7, 5);

        final Button button = new Button(getContext);

        String string = Preferences.loadPrefString(featName, featNum);
        button.setText(Html.fromHtml(featName + ": <font color='" + NumberTxtColor + "'>" + string + "</font>"));

        button.setAllCaps(false);
        button.setLayoutParams(layoutParams);
        button.setBackgroundColor(BTN_COLOR);
        button.setTextColor(TEXT_COLOR_2);
        button.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                AlertDialog.Builder alertName = new AlertDialog.Builder(getContext);

                final EditText editText = new EditText(getContext);
                editText.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                    @Override
                    public void onFocusChange(View v, boolean hasFocus) {
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        if (hasFocus) {
                            imm.toggleSoftInput(InputMethodManager.SHOW_FORCED, InputMethodManager.HIDE_IMPLICIT_ONLY);
                        } else {
                            imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                        }
                    }
                });
                editText.requestFocus();

                alertName.setTitle("Input text");
                alertName.setView(editText);
                LinearLayout layoutName = new LinearLayout(getContext);
                layoutName.setOrientation(LinearLayout.VERTICAL);
                layoutName.addView(editText); // displays the user input bar
                alertName.setView(layoutName);

                alertName.setPositiveButton("OK", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int whichButton) {
                        String str = editText.getText().toString();
                        button.setText(Html.fromHtml(featName + ": <font color='" + NumberTxtColor + "'>" + str + "</font>"));
                        Preferences.changeFeatureString(featName, featNum, str);
                        editText.setFocusable(false);
                    }
                });

                alertName.setNegativeButton("Cancel", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int whichButton) {
                        //dialog.cancel(); // closes dialog
                        InputMethodManager imm = (InputMethodManager) getContext.getSystemService(getContext.INPUT_METHOD_SERVICE);
                        imm.toggleSoftInput(InputMethodManager.HIDE_IMPLICIT_ONLY, 0);
                    }
                });


                if (overlayRequired) {
                    AlertDialog dialog = alertName.create(); // display the dialog
                    dialog.getWindow().setType(Build.VERSION.SDK_INT >= 26 ? 2038 : 2002);
                    dialog.show();
                } else {
                    alertName.show();
                }
            }
        });

        linearLayout.addView(button);
        linLayout.addView(linearLayout);
    }

    private void CheckBox(LinearLayout linLayout, final int featNum, final String featName, boolean switchedOn) {
        final CheckBox checkBox = new CheckBox(getContext);
        checkBox.setText(featName);
        checkBox.setTextColor(TEXT_COLOR_2);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
            checkBox.setButtonTintList(ColorStateList.valueOf(CheckBoxColor));
        checkBox.setChecked(Preferences.loadPrefBool(featName, featNum, switchedOn));
        checkBox.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton buttonView, boolean isChecked) {
                if (checkBox.isChecked()) {
                    Preferences.changeFeatureBool(featName, featNum, isChecked);
                } else {
                    Preferences.changeFeatureBool(featName, featNum, isChecked);
                }
            }
        });
        linLayout.addView(checkBox);
    }

    private void RadioButton(LinearLayout linLayout, final int featNum, String featName, final String list) {
        //Credit: LoraZalora
        final List<String> lists = list == null || list.isEmpty()
                ? new LinkedList<String>()
                : new LinkedList<>(Arrays.asList(list.split(",")));

        final TextView textView = new TextView(getContext);
        textView.setText(featName + ":");
        textView.setTextColor(TEXT_COLOR_2);

        final RadioGroup radioGroup = new RadioGroup(getContext);
        radioGroup.setPadding(10, 5, 10, 5);
        radioGroup.setOrientation(LinearLayout.VERTICAL);
        radioGroup.addView(textView);

        for (int i = 0; i < lists.size(); i++) {
            final RadioButton Radioo = new RadioButton(getContext);
            final String finalfeatName = featName, radioName = lists.get(i);
            View.OnClickListener first_radio_listener = new View.OnClickListener() {
                public void onClick(View v) {
                    textView.setText(Html.fromHtml(finalfeatName + ": <font color='" + NumberTxtColor + "'>" + radioName));
                    Preferences.changeFeatureInt(finalfeatName, featNum, radioGroup.indexOfChild(Radioo));
                }
            };
            System.out.println(lists.get(i));
            Radioo.setText(lists.get(i));
            Radioo.setTextColor(Color.LTGRAY);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                Radioo.setButtonTintList(ColorStateList.valueOf(RadioColor));
            Radioo.setOnClickListener(first_radio_listener);
            radioGroup.addView(Radioo);
        }

        int index = Preferences.loadPrefInt(featName, featNum);
        if (index > 0 && index <= lists.size()) {
            textView.setText(Html.fromHtml(featName + ": <font color='" + NumberTxtColor + "'>" + lists.get(index - 1)));
            RadioButton selected = (RadioButton) radioGroup.getChildAt(index);
            if (selected != null) selected.setChecked(true);
        }
        linLayout.addView(radioGroup);
    }

    // =================== Collapse Button (Horizontal Group Fix) ===================
	private void Collapse(final LinearLayout linLayout, final String text, final boolean expanded) {
		final Context context = linLayout.getContext();

		// ====== Jika belum ada baris collapse, buat baru ======
		LinearLayout collapseRow = new LinearLayout(context);
		collapseRow.setOrientation(LinearLayout.HORIZONTAL);
		collapseRow.setGravity(Gravity.CENTER);
		collapseRow.setPadding(10, 10, 10, 10);
		linLayout.addView(collapseRow); // <--- ini penting biar baris muncul!

		// ====== Gaya tombol collapse ======
		GradientDrawable bg = new GradientDrawable();
		bg.setColor(Color.parseColor("#3A3A3C"));
		bg.setCornerRadius(40);
		bg.setStroke(2, Color.parseColor("#FF42A5F5"));

		// ====== Tombol utama ======
		final TextView title = new TextView(context);
		title.setBackground(bg);
		title.setTextColor(Color.parseColor("#FF42A5F5"));
		Typeface face16 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
		title.setTypeface(face16);
		//title.setTypeface(null, Typeface.BOLD);
		title.setTextSize(20);
		title.setGravity(Gravity.CENTER);
		title.setText("▽ " + text + " ▽");
		title.setPadding(0, 35, 0, 35);

		// Lebar tombol seimbang di satu baris
		LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            0,
            LinearLayout.LayoutParams.WRAP_CONTENT,
            1f
		);
		lp.setMargins(8, 0, 8, 0);
		title.setLayoutParams(lp);

		// ====== Sub-layout isi collapse ======
		final LinearLayout collapseSub = new LinearLayout(context);
		collapseSub.setOrientation(LinearLayout.VERTICAL);
		collapseSub.setPadding(25, 0, 25, 25); // 🔧 PERBAIKAN DI SINI (atas dari 25 → 0)
		collapseSub.setBackgroundColor(Color.parseColor("#202020"));
		collapseSub.setVisibility(View.GONE);
		collapseSub.setAlpha(0f);
		collapseSub.setScaleY(0f);

		// ====== Animasi buka/tutup ======
		final ValueAnimator expandAnim = ValueAnimator.ofFloat(0f, 1f);
		final ValueAnimator collapseAnim = ValueAnimator.ofFloat(1f, 0f);
		expandAnim.setDuration(200);
		collapseAnim.setDuration(150);

		expandAnim.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
				@Override
				public void onAnimationUpdate(ValueAnimator animation) {
					float value = (float) animation.getAnimatedValue();
					collapseSub.setAlpha(value);
					collapseSub.setScaleY(value);
				}
			});

		collapseAnim.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
				@Override
				public void onAnimationUpdate(ValueAnimator animation) {
					float value = (float) animation.getAnimatedValue();
					collapseSub.setAlpha(value);
					collapseSub.setScaleY(value);
					if (value == 0f) collapseSub.setVisibility(View.GONE);
				}
			});

		// ====== Klik open/close ======
		title.setOnClickListener(new View.OnClickListener() {
				boolean isExpanded = expanded;

				@Override
				public void onClick(View v) {
					isExpanded = !isExpanded;

					GradientDrawable activeBg = new GradientDrawable();
					activeBg.setCornerRadius(40);
					activeBg.setStroke(2, Color.parseColor("#FF42A5F5"));
					activeBg.setColor(isExpanded ? Color.parseColor("#3A3A3C") : Color.parseColor("#3A3A3C"));
					title.setBackground(activeBg);

					title.setText(isExpanded ? "△ " + text + " △" : "▽ " + text + " ▽");

					if (isExpanded) {
						collapseSub.setVisibility(View.VISIBLE);
						expandAnim.start();
					} else {
						collapseAnim.start();
					}
				}
			});

		// ====== Tambahkan tombol ke baris horizontal ======
		collapseRow.addView(title);

		// ====== Tambahkan isi collapse di bawah baris ======
		linLayout.addView(collapseSub);

		// Simpan referensi untuk CollapseAdd_
		mCollapse = collapseSub;
	}
	

    private void Category(LinearLayout linLayout, String text) {
        TextView textView = new TextView(getContext);
        textView.setBackgroundColor(CategoryBG);
        textView.setText(Html.fromHtml(text));
        textView.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(MATCH_PARENT, MATCH_PARENT);
        layoutParams.setMargins(14, 5, 14, 5);
        textView.setLayoutParams(layoutParams);
		Typeface face70 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
		textView.setTypeface(face70);
        textView.setTextColor(TEXT_COLOR);
        textView.setPadding(0, 5, 0, 5);
        GradientDrawable CRNSR90 = new GradientDrawable();
        CRNSR90.setColor(Color.parseColor("#3A3A3C"));
        CRNSR90.setCornerRadii(new float[] { 50, 50, 50, 50, 50, 50, 50, 50});
        CRNSR90.setStroke(2, Color.parseColor("#FF42A5F5"));
        textView.setBackground(CRNSR90);
        linLayout.addView(textView);
        
       
    }

    private void TextView(LinearLayout linLayout, String text) {
        TextView textView = new TextView(getContext);
        textView.setText(Html.fromHtml(text));
		Typeface face70 = Typeface.createFromAsset(getContext.getAssets(), "fonts/DaniDan.ttf");
		textView.setTypeface(face70);
        textView.setTextColor(TEXT_COLOR_2);
        textView.setPadding(10, 5, 10, 5);
        linLayout.addView(textView);
    }

    private void WebTextView(LinearLayout linLayout, String text) {
        WebView wView = new WebView(getContext);
        wView.loadData(text, "text/html", "utf-8");
        wView.setBackgroundColor(0x00000000); //Transparent
        wView.setPadding(0, 5, 0, 5);
        
        linLayout.addView(wView);
    }

    private boolean isViewCollapsed() {
        return rootFrame == null || mCollapsed.getVisibility() == View.VISIBLE;
    }

    //For our image a little converter
    private int convertDipToPixels(int i) {
        return (int) ((((float) i) * getContext.getResources().getDisplayMetrics().density) + 0.5f);
    }

    private int dp(int i) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, (float) i, getContext.getResources().getDisplayMetrics());
    }

    public void setVisibility(int view) {
        if (rootFrame != null) {
            rootFrame.setVisibility(view);
        }
    }

    private void removeWindow() {
        if (!windowAdded || mWindowManager == null || rootFrame == null) return;
        try {
            mWindowManager.removeViewImmediate(rootFrame);
        } catch (IllegalArgumentException ignored) {
            // The window may already have been removed by Android.
        } finally {
            windowAdded = false;
        }
    }

    public void onDestroy() {
        destroyed = true;
        if (menuLoader != null) {
            menuHandler.removeCallbacks(menuLoader);
            menuLoader = null;
        }
        if (activeMenu == this) activeMenu = null;
        removeWindow();
    }
}
