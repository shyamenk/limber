#include "catalog.h"

double Routine::seconds() const {
    double total = 0;
    for (const Exercise &exercise : exercises)
        total += gap + exercise.seconds();
    return total;
}

QList<Routine> Catalog::routines() {
    const QString posturite = "Posturite, Workstation Exercises";
    const QString posturiteLink = "https://www.qmu.ac.uk/media/8d8921c66873812/workstation-exercises.pdf";
    const QString kaiser = "Kaiser Permanente, Wrist: Exercises";
    const QString kaiserLink =
        "https://healthy.kaiserpermanente.org/health-wellness/health-encyclopedia/he.Wrist-Exercises.ad1518";

    // Holds and repetitions stay within what each source says.
    const Exercise shoulderRolls{"shoulder-rolls",
                                 Exercise::Repeat,
                                 1.5,
                                 0,
                                 10,
                                 1,
                                 tr("Shoulder rolls"),
                                 tr("Roll your shoulders slowly up, back and down."),
                                 tr("Don't rush. Keep your arms loose."),
                                 tr("Feel it around your shoulders."),
                                 posturite,
                                 posturiteLink};
    const Exercise sideNeck{"side-neck",
                            Exercise::Hold,
                            2,
                            10,
                            3,
                            2,
                            tr("Side neck stretch"),
                            tr("Lower your ear slowly towards your shoulder."),
                            tr("Don't lift your shoulder to meet your ear."),
                            tr("Feel it along the other side of your neck."),
                            posturite,
                            posturiteLink};
    const Exercise chinTuck{"chin-tuck",
                            Exercise::Repeat,
                            2,
                            10,
                            3,
                            1,
                            tr("Chin tuck"),
                            tr("Glide your head straight back, as if making a double chin."),
                            tr("Don't lift or drop your chin."),
                            tr("Feel it at the back of your neck."),
                            posturite,
                            posturiteLink};
    const Exercise bladeSqueeze{"blade-squeeze",
                                Exercise::Repeat,
                                2,
                                5,
                                3,
                                1,
                                tr("Shoulder-blade squeeze"),
                                tr("Hands behind your head. Draw your shoulder blades together."),
                                tr("Don't pull on your head, and keep breathing."),
                                tr("Feel it in your shoulders and upper back."),
                                "Vanderbilt Health, Simple desk stretches",
                                "https://my.vanderbilthealth.com/?p=40626"};
    const Exercise palmUp{"wrist-palm-up",
                          Exercise::Hold,
                          2,
                          15,
                          2,
                          2,
                          tr("Palm-up wrist stretch"),
                          tr("Arm forward, palm up. Ease your fingers down with your other hand."),
                          tr("Don't force your fingers. Stop at a mild stretch."),
                          tr("Feel it along the inside of your forearm."),
                          kaiser,
                          kaiserLink};
    const Exercise palmDown{"wrist-palm-down",
                            Exercise::Hold,
                            2,
                            15,
                            2,
                            2,
                            tr("Back-of-forearm stretch"),
                            tr("Arm forward, palm down. Ease your fingers down with your other hand."),
                            tr("Don't force your fingers. Stop at a mild stretch."),
                            tr("Feel it along the back of your forearm."),
                            kaiser,
                            kaiserLink};
    const Exercise palmsTogether{"palms-together",
                                 Exercise::Hold,
                                 2,
                                 15,
                                 2,
                                 1,
                                 tr("Palms-together stretch"),
                                 tr("Palms together below your chin. Slowly lower your hands."),
                                 tr("Don't let your palms come apart."),
                                 tr("Feel it under your forearms."),
                                 kaiser,
                                 kaiserLink};
    const QString nhs = "NHS, Sitting exercises";
    const QString nhsLink = "https://www.nhs.uk/live-well/exercise/sitting-exercises/";
    const QString bhf = "British Heart Foundation, Chair-based exercises";
    const QString bhfLink =
        "https://www.bhf.org.uk/informationsupport/heart-matters-magazine/activity/chair-based-exercises";
    const QString chair =
        tr("Sit on a stable chair with both feet flat on the floor. If it has wheels, lock them or use another chair.");

    // The side bend's and march's sources give no hold, so theirs is only a
    // moment to change direction.
    const Exercise twist{"twist",
                         Exercise::Hold,
                         2,
                         5,
                         5,
                         2,
                         tr("Upper-body twist"),
                         tr("Cross your arms, hands to your shoulders. Turn your upper body."),
                         tr("Don't let your hips turn."),
                         tr("Feel it around your ribs and upper back."),
                         nhs,
                         nhsLink,
                         true,
                         chair};
    const Exercise sideBend{"side-bend",
                            Exercise::Repeat,
                            2,
                            1,
                            6,
                            2,
                            tr("Side bend"),
                            tr("Arms by your sides. Lean slowly to one side, then come back up."),
                            tr("Don't lean forwards or backwards, or lift your hips."),
                            tr("Feel it along the other side of your waist."),
                            bhf,
                            bhfLink,
                            true,
                            chair};
    const Exercise march{"seated-march",
                         Exercise::Repeat,
                         1.5,
                         1,
                         5,
                         2,
                         tr("Seated march"),
                         tr("Sit away from the backrest and hold the seat. Lift one bent leg."),
                         tr("Don't lean back or drop your foot."),
                         tr("Feel it in your hips and thighs."),
                         nhs,
                         nhsLink,
                         true,
                         chair};

    // The Desk reset. docs/PRD.md compares what their sources say.
    const QString santaCruz = "UC Santa Cruz, Stretching exercises";
    const QString santaCruzLink = "https://ehs.ucsc.edu/?p=1804";
    const Source florida{"University of Florida, Office ergonomics",
                         "https://www.ehs.ufl.edu/wp-content/uploads/2025/10/EHS-Office-Ergonomics-Pamphlet_2025.pdf"};
    const Source ccohs{"CCOHS (Canada), Stretching at the workstation",
                       "https://www.ccohs.ca/oshanswers/ergonomics/office/stretching.html"};
    const Source boston{
        "Boston University, Computer workstation stretches",
        "https://www.bu.edu/ehs/residential-safety-home/residential-safety-programs-services/"
        "industrial-hygiene/ergonomics-2/computer-workstation-ergonomics/computer-workstation-stretches/"};
    const Source virginia{"Virginia Tech, Ergonomics",
                          "https://healthcenter.vt.edu/content/dam/healthcenter_vt_edu/assets/docs/Ergo.pdf"};
    const Exercise neckTurn{"neck-turn",
                            Exercise::Hold,
                            2,
                            5,
                            3,
                            2,
                            tr("Neck turn"),
                            tr("Shoulders down. Turn your head slowly to look over one shoulder."),
                            tr("Don't turn your shoulders or tip your head."),
                            tr("Feel it along the other side of your neck."),
                            nhs,
                            nhsLink,
                            true,
                            {},
                            {florida, {bhf, bhfLink}}};
    // The movement is from this source, which holds it for 15 to 20 seconds. The
    // shorter hold is the University of Florida's, listed in the PRD.
    const Exercise armAcross{"arm-across",
                             Exercise::Hold,
                             2,
                             10,
                             1,
                             2,
                             tr("Arm across chest"),
                             tr("Hold one arm just above the elbow. Draw it across your chest."),
                             tr("Don't pull on the elbow itself or twist your body."),
                             tr("Feel it behind your shoulder."),
                             santaCruz,
                             santaCruzLink,
                             false,
                             {},
                             {florida, ccohs}};
    const Exercise overheadReach{"overhead-reach",
                                 Exercise::Hold,
                                 2,
                                 10,
                                 2,
                                 1,
                                 tr("Overhead reach"),
                                 tr("Interlace your fingers above your head, palms up. Straighten your arms."),
                                 tr("Don't arch your back or hold your breath."),
                                 tr("Feel it in your arms and the sides of your ribs."),
                                 santaCruz,
                                 santaCruzLink,
                                 false,
                                 {},
                                 {boston, ccohs}};
    const Exercise fingerSpread{"finger-spread",
                                Exercise::Hold,
                                2,
                                10,
                                2,
                                1,
                                tr("Finger spread"),
                                tr("Start with loose fists. Open your hands and spread your fingers wide."),
                                tr("Don't strain. Stop at a mild stretch."),
                                tr("Feel it across your palms and fingers."),
                                santaCruz,
                                santaCruzLink,
                                false,
                                {},
                                {boston, virginia}};
    // Its source gives no hold, so this is only a moment to change direction.
    const Exercise anklePoints{"ankle-points",
                               Exercise::Repeat,
                               1,
                               0.75,
                               8,
                               2,
                               tr("Ankle points"),
                               tr("Hold the seat and lift one foot. Point your toes away, then back towards you."),
                               tr("Don't move your leg, only your foot."),
                               tr("Feel it in your calf and around your ankle."),
                               bhf,
                               bhfLink,
                               false,
                               chair,
                               {{nhs, nhsLink}, ccohs}};
    return {{"neck", tr("Neck and shoulders"), {shoulderRolls, sideNeck, chinTuck, bladeSqueeze}},
            {"wrists", tr("Wrists"), {palmUp, palmDown, palmsTogether}},
            {"back", tr("Back"), {twist, sideBend, march}},
            {"desk", tr("Desk reset"), {neckTurn, armAcross, overheadReach, fingerSpread, anklePoints}}};
}
